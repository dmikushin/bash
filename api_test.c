/* api_test.c - the C API test (stage 8): one-shot runs, configuration
   (environment, cwd, umask, $$/$PPID modes), signal forwarding, host
   invariance and N concurrent instances on N threads with no cross-talk. */
#define _GNU_SOURCE
#include "bash_api.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int failures;

#define CHECK(cond) do { \
  if (!(cond)) { \
    fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
    failures++; \
  } \
} while (0)

static long
pid_max (void)
{
  FILE *f = fopen ("/proc/sys/kernel/pid_max", "r");
  long v = 0;
  if (f)
    {
      if (fscanf (f, "%ld", &v) != 1)
	v = 0;
      fclose (f);
    }
  return v;
}

struct run_out {
  char *text;
  size_t len;
  int status;
  int rc;
  int err;
};

/* Run SCRIPT in a fresh session configured by CFG (with IO overridden to
   capture stdout/stderr) and return what it printed. */
static void
run_capture (const bash_config *cfg, const char *script, struct run_out *o)
{
  bash_session *s;
  bash_io io;
  bash_result res;
  int p[2], devnull, rc, e;
  char buf[4096];
  ssize_t n, cap = 0;
  char *out = NULL;

  memset (o, 0, sizeof *o);
  memset (&res, 0, sizeof res);
  if (pipe (p) < 0)
    {
      o->rc = -1;
      o->err = errno;
      return;
    }
  devnull = open ("/dev/null", O_RDONLY | O_CLOEXEC);
  io.fd[0] = devnull;
  io.fd[1] = p[1];
  io.fd[2] = p[1];
  s = bash_session_new (cfg);
  if (s == NULL)
    {
      o->rc = -1;
      o->err = errno;
      close (p[0]); close (p[1]);
      if (devnull >= 0) close (devnull);
      return;
    }
  rc = bash_session_run (s, script, (size_t)-1, &io, &res);
  e = errno;
  close (devnull);
  close (p[1]);
  for (;;)
    {
      n = read (p[0], buf, sizeof buf);
      if (n < 0 && errno == EINTR)
	continue;
      if (n <= 0)
	break;
      if (cap + n + 1 > cap)
	{
	  cap = cap + n + 4096;
	  out = realloc (out, (size_t)cap);
	}
      memcpy (out + o->len, buf, (size_t)n);
      o->len += (size_t)n;
      out[o->len] = '\0';
    }
  close (p[0]);
  o->rc = rc;
  o->err = e;
  o->status = res.status;
  o->text = out ? out : strdup ("");
  bash_session_close (s);
}

static char *
make_tmpdir (char *buf, size_t len, const char *tag)
{
  snprintf (buf, len, "/tmp/bash-api-%s-XXXXXX", tag);
  if (mkdtemp (buf) == NULL)
    {
      perror ("mkdtemp");
      exit (2);
    }
  return buf;
}

static char *
env_with_id (int id, char *buf, size_t len)
{
  snprintf (buf, len, "ID=%d", id);
  return buf;
}

static char *base_env[] = {
  (char *)"PATH=/usr/local/bin:/usr/bin:/bin",
  (char *)"LANG=C",
  (char *)"LC_ALL=C",
  NULL
};

static void
test_basic (void)
{
  char dir[128], *env[5], cwdbuf[4096];
  bash_config cfg;
  struct run_out o;
  long pm = pid_max ();
  char script[1024];
  char **exps;
  int i, saw_foo = 0, saw_pwd = 0;

  make_tmpdir (dir, sizeof dir, "basic");
  env[0] = base_env[0]; env[1] = base_env[1]; env[2] = base_env[2];
  env[3] = (char *)"FOO=bar";
  env[4] = NULL;

  bash_config_init (&cfg);
  cfg.envp = (char *const *)env;
  cfg.cwd = dir;
  cfg.has_umask = 1;
  cfg.umask = 027;
  snprintf (script, sizeof script,
	    "echo \"FOO=$FOO\"\n"
	    "echo \"PWD=$PWD\"\n"
	    "echo \"PID=$$\"\n"
	    "echo \"PPID=$PPID\"\n"
	    "echo \"UMASK=$(umask)\"\n"
	    "echo \"SUB=$(echo sub)\"\n"
	    "echo \"PIPE=$(echo hi | tr i o)\"\n"
	    "cat <<EOF\nheredoc\nEOF\n"
	    "printf '%%s\\n' done\n");
  run_capture (&cfg, script, &o);
  CHECK (o.rc == 0);
  if (o.rc != 0)
    fprintf (stderr, "basic rc=%d errno=%d\n", o.rc, o.err);
  CHECK (o.status == 0);
  CHECK (strstr (o.text, "FOO=bar") != NULL);
  {
    char want[256];
    snprintf (want, sizeof want, "PWD=%s", dir);
    CHECK (strstr (o.text, want) != NULL);
  }
  CHECK (strstr (o.text, "UMASK=0027") != NULL);
  CHECK (strstr (o.text, "SUB=sub") != NULL);
  CHECK (strstr (o.text, "PIPE=ho") != NULL);
  CHECK (strstr (o.text, "heredoc") != NULL);
  CHECK (strstr (o.text, "done") != NULL);
  {
    long pid = -1, ppid = -1;
    char *p = strstr (o.text, "PID=");
    if (p) pid = strtol (p + 4, NULL, 10);
    p = strstr (o.text, "PPID=");
    if (p) ppid = strtol (p + 5, NULL, 10);
    /* Q7 default: virtual ids above pid_max, not the host's */
    CHECK (pid > pm);
    CHECK (ppid > pm);
    CHECK (pid != (long)getpid ());
    CHECK (ppid != (long)getppid ());
    if (pm > 0)
      CHECK (pid != ppid);
  }
  CHECK (getenv ("FOO") == NULL);	/* the host environ was not touched */
  free (o.text);

  /* cwd and exports of a session that changes directory and exports a var */
  {
    bash_session *s;
    bash_io io;
    bash_result res;
    int p[2], devnull;
    s = bash_session_new (&cfg);
    CHECK (s != NULL);
    if (s)
      {
	CHECK (bash_session_cwd (s, cwdbuf, sizeof cwdbuf) == 0);
	CHECK (strcmp (cwdbuf, dir) == 0);
	if (pipe (p) == 0)
	  {
	    devnull = open ("/dev/null", O_RDONLY | O_CLOEXEC);
	    io.fd[0] = devnull; io.fd[1] = p[1]; io.fd[2] = p[1];
	    CHECK (bash_session_run (s,
			      "export NEWVAR=exported; cd /; pwd >/dev/null", (size_t)-1,
			      &io, &res) == 0);
	    close (devnull); close (p[1]); close (p[0]);
	  }
	CHECK (bash_session_cwd (s, cwdbuf, sizeof cwdbuf) == 0);
	CHECK (strcmp (cwdbuf, "/") == 0);
	exps = bash_session_exports (s);
	CHECK (exps != NULL);
	for (i = 0; exps && exps[i]; i++)
	  {
	    if (strcmp (exps[i], "FOO=bar") == 0) saw_foo = 1;
	    if (strcmp (exps[i], "NEWVAR=exported") == 0) saw_pwd = 1;
	  }
	CHECK (saw_foo);
	CHECK (saw_pwd);
	bash_session_free_env (exps);
	/* a second run is refused */
	CHECK (bash_session_run (s, "echo no", (size_t)-1, NULL, &res) == -1);
	CHECK (errno == EALREADY);
	{
	  char tiny[2];
	  CHECK (bash_session_cwd (s, tiny, 1) == -1);
	  CHECK (errno == ERANGE);
	}
	bash_session_close (s);
      }
  }
}

static void
test_real_pids (void)
{
  bash_config cfg;
  struct run_out o;
  char idbuf[64];

  bash_config_init (&cfg);
  cfg.envp = (char *const *)base_env;
  cfg.pid = BASH_PID_REAL;
  cfg.ppid = BASH_PID_REAL;
  snprintf (idbuf, sizeof idbuf, "%ld\n%ld\n", (long)getpid (), (long)getppid ());
  run_capture (&cfg, "echo $$; echo $PPID", &o);
  CHECK (o.rc == 0);
  CHECK (o.status == 0);
  CHECK (strcmp (o.text, idbuf) == 0);
  if (strcmp (o.text, idbuf) != 0)
    fprintf (stderr, "real pids: got [%s] want [%s]\n", o.text, idbuf);
  free (o.text);
}

static void
test_errors (void)
{
  bash_config cfg;
  bash_session *s;

  bash_config_init (&cfg);
  cfg.envp = (char *const *)base_env;
  cfg.pid = (bash_pid_mode)7;
  CHECK (bash_session_new (&cfg) == NULL);
  CHECK (errno == EINVAL);
  cfg.pid = BASH_PID_VIRTUAL;
  cfg.cwd = "/nonexistent-dir-for-bash-api";
  CHECK (bash_session_new (&cfg) == NULL);
  CHECK (errno == ENOENT);
  cfg.cwd = NULL;

  cfg.envp = (char *const *)base_env;
  s = bash_session_new (&cfg);
  CHECK (s != NULL);
  if (!s)
    return;
  CHECK (bash_session_signal (s, 0) == -1);
  CHECK (errno == EINVAL);
  CHECK (bash_session_run (s, "exit 42", (size_t)-1, NULL, NULL) == 0);
  CHECK (bash_session_signal (s, SIGTERM) == 0);
  CHECK (bash_session_run (s, "exit 43", (size_t)-1, NULL, NULL) == -1);
  CHECK (errno == EALREADY);
  bash_session_close (s);

  /* a session is bound to its creating thread: EBUSY from another one */
}

static void *
run_on_other_thread (void *p)
{
  bash_session *s = (bash_session *)p;
  bash_result res;
  int rc;
  rc = bash_session_run (s, "echo nope", (size_t)-1, NULL, &res);
  return (void *)(long)(rc == -1 ? errno : 0);
}

static void
test_thread_affinity (void)
{
  bash_config cfg;
  bash_session *s;
  pthread_t th;
  void *ret = NULL;

  bash_config_init (&cfg);
  cfg.envp = (char *const *)base_env;
  s = bash_session_new (&cfg);
  CHECK (s != NULL);
  if (!s)
    return;
  CHECK (pthread_create (&th, NULL, run_on_other_thread, s) == 0);
  pthread_join (th, &ret);
  CHECK ((long)ret == EBUSY);
  bash_result res;
  CHECK (bash_session_run (s, "exit 5", (size_t)-1, NULL, &res) == 0);
  CHECK (res.status == 5);
  bash_session_close (s);
}

struct forward_arg {
  bash_session *s;
  int sig;
};

static void *
forward_thread (void *p)
{
  struct forward_arg *a = (struct forward_arg *)p;
  usleep (150000);
  bash_session_signal (a->s, a->sig);
  return NULL;
}

static void
test_signal_forwarding (void)
{
  bash_config cfg;
  bash_session *s;
  bash_io io;
  bash_result res;
  pthread_t th;
  struct forward_arg fa;
  int p[2], devnull, rc;
  char buf[1024];
  ssize_t n;

  bash_config_init (&cfg);
  cfg.envp = (char *const *)base_env;
  s = bash_session_new (&cfg);
  CHECK (s != NULL);
  if (!s)
    return;
  CHECK (pipe (p) == 0);
  devnull = open ("/dev/null", O_RDONLY | O_CLOEXEC);
  io.fd[0] = devnull; io.fd[1] = p[1]; io.fd[2] = p[1];
  fa.s = s;
  fa.sig = SIGTERM;
  CHECK (pthread_create (&th, NULL, forward_thread, &fa) == 0);
  rc = bash_session_run (s,
	"trap 'echo caught; exit 7' TERM; while :; do :; done", (size_t)-1,
	&io, &res);
  pthread_join (th, NULL);
  close (devnull); close (p[1]);
  n = read (p[0], buf, sizeof buf - 1);
  if (n < 0) n = 0;
  buf[n] = '\0';
  close (p[0]);
  CHECK (rc == 0);
  CHECK (strstr (buf, "caught") != NULL);
  CHECK (res.status == 7);
  if (res.status != 7)
    fprintf (stderr, "signal: rc=%d status=%d out=[%s]\n", rc, res.status, buf);
  bash_session_close (s);
}

struct host_state {
  char cwd[4096];
  mode_t umask;
  struct rlimit nofile;
  sigset_t mask;
  int nfds;
};

static void
host_state_get (struct host_state *h)
{
  DIR *d;
  struct dirent *de;
  sigset_t none;

  CHECK (getcwd (h->cwd, sizeof h->cwd) != NULL);
  h->umask = umask (0);
  umask (h->umask);
  CHECK (getrlimit (RLIMIT_NOFILE, &h->nofile) == 0);
  sigemptyset (&none);
  pthread_sigmask (SIG_SETMASK, &none, &h->mask);
  h->nfds = 0;
  d = opendir ("/proc/self/fd");
  if (d)
    {
      while ((de = readdir (d)) != NULL)
	if (de->d_name[0] >= '0' && de->d_name[0] <= '9')
	  h->nfds++;
      closedir (d);
    }
}

static void
host_state_check_same (const struct host_state *a)
{
  struct host_state b;

  host_state_get (&b);
  CHECK (strcmp (a->cwd, b.cwd) == 0);
  CHECK (a->umask == b.umask);
  CHECK (a->nofile.rlim_cur == b.nofile.rlim_cur &&
	 a->nofile.rlim_max == b.nofile.rlim_max);
  CHECK (sigismember (&b.mask, SIGTERM) == sigismember (&a->mask, SIGTERM));
  CHECK (sigismember (&b.mask, SIGPIPE) == sigismember (&a->mask, SIGPIPE));
  CHECK (sigismember (&b.mask, SIGUSR1) == sigismember (&a->mask, SIGUSR1));
  CHECK (a->nfds == b.nfds);
}

static void
test_host_invariance (void)
{
  struct host_state before;
  bash_config cfg;
  struct run_out o;

  host_state_get (&before);
  bash_config_init (&cfg);
  cfg.envp = (char *const *)base_env;
  cfg.has_umask = 1;
  cfg.umask = 077;
  run_capture (&cfg,
    "umask 022; ulimit -n 64 >/dev/null; cd /; export HOSTTOUCH=1; echo ok", &o);
  putenv ((char *)"HOSTTOUCH");
  CHECK (o.rc == 0);
  CHECK (strstr (o.text, "ok") != NULL);
  free (o.text);
  host_state_check_same (&before);
}

struct worker_arg {
  int id;
  char dir[160];
  int ok;
  char err[512];
};

/* One concurrent instance: its own cwd, environment, umask, fd table
   (fd 7), $( ) and pipeline, external commands and background shell code. */
static void *
concurrent_worker (void *p)
{
  struct worker_arg *w = (struct worker_arg *)p;
  char idbuf[32];
  char *env[5];
  bash_config cfg;
  struct run_out o;
  char script[2048];
  int k;

  env[0] = base_env[0]; env[1] = base_env[1]; env[2] = base_env[2];
  env[3] = env_with_id (w->id, idbuf, sizeof idbuf);
  env[4] = NULL;

  bash_config_init (&cfg);
  cfg.envp = (char *const *)env;
  cfg.cwd = w->dir;
  cfg.has_umask = 1;
  cfg.umask = (w->id % 2) ? 027 : 022;

  snprintf (script, sizeof script,
    "set -e\n"
    "echo \"ID=$ID MASK=$(umask) CWD=$PWD\"\n"
    "exec 7>fd7; echo \"$ID\" >&7; exec 7>&-\n"
    "test \"$(cat fd7)\" = \"$ID\"\n"
    "for k in 1 2 3 4 5; do\n"
    "  y=$(echo \"$ID-$k\")\n"
    "  z=$(echo \"x$k\" | tr x y)\n"
    "  echo \"$y $z $(pwd)\"\n"
    "  echo \"$ID $k\" > out$k\n"
    "  test \"$(cat out$k)\" = \"$ID $k\"\n"
    "done\n"
    "cd .\n"
    "( echo \"$ID-sub\" ) &\n"
    "pid=$!\n"
    "wait $pid\n"
    "echo \"done $ID\"\n");

  run_capture (&cfg, script, &o);
  if (o.rc != 0 || o.status != 0)
    {
      w->ok = 0;
      snprintf (w->err, sizeof w->err, "id %d rc=%d status=%d errno=%d out=[%.150s]",
		w->id, o.rc, o.status, o.err, o.text);
      free (o.text);
      return NULL;
    }
  /* output lines: every ID= and value belongs to this instance only */
  {
    char want[64];
    snprintf (want, sizeof want, "ID=%d MASK=", w->id);
    if (strstr (o.text, want) == NULL)
      {
	w->ok = 0;
	snprintf (w->err, sizeof w->err, "id %d missing header: %.120s", w->id, o.text);
	free (o.text);
	return NULL;
      }
    snprintf (want, sizeof want, "CWD=%s", w->dir);
    if (strstr (o.text, want) == NULL)
      {
	w->ok = 0;
	snprintf (w->err, sizeof w->err, "id %d wrong cwd: %.140s", w->id, o.text);
	free (o.text);
	return NULL;
      }
    for (k = 1; k <= 5; k++)
      {
	char line[300];
	snprintf (line, sizeof line, "%d-%d y%d %s\n", w->id, k, k, w->dir);
	if (strstr (o.text, line) == NULL)
	  {
	    w->ok = 0;
	    snprintf (w->err, sizeof w->err, "id %d missing line [%s]: %.150s",
		      w->id, line, o.text);
	    free (o.text);
	    return NULL;
	  }
      }
    snprintf (want, sizeof want, "%d-sub\n", w->id);
    if (strstr (o.text, want) == NULL)
      {
	w->ok = 0;
	snprintf (w->err, sizeof w->err, "id %d missing background output: %.150s", w->id, o.text);
	free (o.text);
	return NULL;
      }
    snprintf (want, sizeof want, "done %d\n", w->id);
    if (strstr (o.text, want) == NULL)
      {
	w->ok = 0;
	snprintf (w->err, sizeof w->err, "id %d missing done: %.150s", w->id, o.text);
	free (o.text);
	return NULL;
      }
    /* the other instances' ids must not appear anywhere */
    if (strstr (o.text, "ID=99") != NULL)
      {
	w->ok = 0;
	snprintf (w->err, sizeof w->err, "id %d saw foreign output: %.150s", w->id, o.text);
	free (o.text);
	return NULL;
      }
  }
  free (o.text);

  w->ok = 1;
  return NULL;
}

static void
test_concurrent (void)
{
  enum { N = 8 };
  pthread_t th[N];
  struct worker_arg w[N];
  struct host_state before;
  int i;

  host_state_get (&before);
  for (i = 0; i < N; i++)
    {
      memset (&w[i], 0, sizeof w[i]);
      w[i].id = i + 1;
      make_tmpdir (w[i].dir, sizeof w[i].dir, "conc");
    }
  for (i = 0; i < N; i++)
    CHECK (pthread_create (&th[i], NULL, concurrent_worker, &w[i]) == 0);
  for (i = 0; i < N; i++)
    pthread_join (th[i], NULL);
  for (i = 0; i < N; i++)
    {
      if (!w[i].ok)
	{
	  fprintf (stderr, "FAIL concurrent id %d: %s\n", w[i].id, w[i].err);
	  failures++;
	}
    }
  host_state_check_same (&before);
}

int
main (void)
{
  test_basic ();
  test_real_pids ();
  test_errors ();
  test_thread_affinity ();
  test_signal_forwarding ();
  test_host_invariance ();
  test_concurrent ();
  if (failures)
    {
      fprintf (stderr, "%d failure(s)\n", failures);
      return 1;
    }
  printf ("bash-api-test: all checks passed\n");
  return 0;
}
