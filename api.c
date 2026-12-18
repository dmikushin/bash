/* api.c - the public API of libbash (stage 8, DESIGN.md 8).

   A session owns one Bash object and runs one shell invocation.  The
   invocation runs on a raw clone thread with its own file-descriptor table
   (no CLONE_FILES; the same thread mechanics as a stage 7 clone, clone.c),
   so everything the shell does to its descriptors - shadow stdio, pipes,
   redirections, close - happens in that thread's private table and reaches
   neither the host nor another session.  The worker thread sees the host's
   fds as they were at spawn (the session's three lent stdio fds, its
   directory handle, its wake and completion eventfds); it closes every other
   inherited descriptor first and moves its own handles into a reserved
   high range (850..852) so that the script's fds 3.. cannot collide with
   them.  Real signals are blocked on the worker thread: the
   host forwards them through bash_session_signal, which records them in
   the instance's pending set and writes the wake eventfd.

   The host's thread is blocked in api_run while the invocation runs, and
   no process-global state is changed: cwd, umask, rlimits, locale (the
   workers' uselocale is thread-local), signal mask and dispositions stay
   the host's (the library installs no handlers; init_signal_dispositions
   only reads them). */

#include "bash_api.h"
#include "bash_class.h"

#include <dirent.h>
#include <fcntl.h>
#include <new>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <unistd.h>

/* Reserved fd numbers in the worker's private table (the script sees only
   0..2 and the fds it opens itself; Bash reserves 800/801/900+ for clones
   and stdio shadows). */
#define SH_API_WAKE_FD 850	/* the session wake eventfd */
#define SH_API_CWD_FD  852	/* the instance directory handle */
#define SH_API_TMP_FD  870	/* temporary dups while mapping lent 0/1/2 */

struct bash_session {
  Bash *b;
  pthread_t owner;
  int has_owner;
  int ran;
  int closed;			/* accessed atomically by bash_session_signal */
  int wake_fd;			/* caller's fd of the wake eventfd */
  int cwd_fd;			/* caller's fd of the initial directory */
  char **env;			/* copy of the configured environment */
  char **env_used;		/* env handed to the run (owned by Bash) */
  int io_fd[3];
  int argc;
  char **argv;
  char *cwd_path;
  int status;
  struct sh_api_thread thread;
  int thread_started;
};

static char **
api_env_copy (char *const *envp)
{
  size_t n = 0, i;
  char **v;

  while (envp && envp[n])
    n++;
  v = (char **)calloc (n + 1, sizeof *v);
  if (v == NULL)
    return NULL;
  for (i = 0; i < n; i++)
    {
      size_t len = strlen (envp[i]);
      v[i] = (char *)malloc (len + 1);
      if (v[i] == NULL)
	{
	  while (i > 0)
	    free (v[--i]);
	  free (v);
	  return NULL;
	}
      memcpy (v[i], envp[i], len + 1);
    }
  v[n] = NULL;
  return v;
}

static void
api_env_free (char **v)
{
  size_t i;

  if (v == NULL)
    return;
  for (i = 0; v[i]; i++)
    free (v[i]);
  free (v);
}

BASH_API void
bash_session_free_env (char **env)
{
  api_env_free (env);
}

BASH_API void
bash_config_init (bash_config *cfg)
{
  if (cfg == NULL)
    return;
  memset (cfg, 0, sizeof *cfg);
  cfg->envp = NULL;
  cfg->cwd = NULL;
  cfg->has_umask = 0;
  cfg->umask = 0;
  cfg->pid = BASH_PID_VIRTUAL;
  cfg->ppid = BASH_PID_VIRTUAL;
  cfg->isolate_fds = 1;
}

static char *
api_fd_path (int fd)
{
  char link[64], path[PATH_MAX + 1];
  ssize_t n;

  snprintf (link, sizeof link, "/proc/self/fd/%d", fd);
  n = readlink (link, path, PATH_MAX);
  if (n <= 0 || n >= PATH_MAX)
    return NULL;
  path[n] = '\0';
  return strdup (path);
}

BASH_API bash_session *
bash_session_new (const bash_config *cfg)
{
  bash_session *s;
  Bash *b;
  int fd, e;
  const char *cwd;

  if (cfg == NULL ||
      (cfg->pid != BASH_PID_VIRTUAL && cfg->pid != BASH_PID_REAL) ||
      (cfg->ppid != BASH_PID_VIRTUAL && cfg->ppid != BASH_PID_REAL))
    {
      errno = EINVAL;
      return NULL;
    }

  s = (bash_session *)calloc (1, sizeof *s);
  if (s == NULL)
    return NULL;
  s->wake_fd = s->cwd_fd = -1;
  s->io_fd[0] = s->io_fd[1] = s->io_fd[2] = -1;

  b = (Bash *)calloc (1, sizeof *b);
  if (b == NULL)
    {
      e = ENOMEM;
      goto fail;
    }
  ::new ((void *)b) Bash ();
  s->b = b;

  b->sh_pid_virtual = (cfg->pid == BASH_PID_VIRTUAL);
  b->sh_ppid_virtual = (cfg->ppid == BASH_PID_VIRTUAL);
  /* the invocation runs on a worker thread with its own fd table: /dev/fd
     and /proc/self/fd paths resolve through /proc/thread-self, and an exec
     cannot replace the host process */
  b->sh_thread_fd_private = 1;
  b->sh_isolate_fds = cfg->isolate_fds ? 1 : 0;
  if (cfg->has_umask)
    {
      b->sh_umask = (mode_t)(cfg->umask & 0777);
      b->sh_umask_set = 1;
    }

  cwd = cfg->cwd;
  if (cwd != NULL && *cwd != '\0')
    fd = openat (AT_FDCWD, cwd, O_PATH | O_DIRECTORY | O_CLOEXEC);
  else
    fd = openat (AT_FDCWD, ".", O_PATH | O_DIRECTORY | O_CLOEXEC);
  if (fd < 0)
    {
      e = errno;
      goto fail;
    }
  b->sh_cwd_fd = fd;
  s->cwd_fd = fd;
  s->cwd_path = api_fd_path (fd);

  s->env = api_env_copy (cfg->envp ? cfg->envp : environ);
  if (s->env == NULL && (cfg->envp ? cfg->envp[0] : environ[0]) != NULL)
    {
      e = ENOMEM;
      goto fail;
    }

  s->wake_fd = eventfd (0, EFD_CLOEXEC | EFD_NONBLOCK);
  if (s->wake_fd < 0)
    {
      e = errno;
      goto fail;
    }

  /* the host's start-up signal dispositions (read only, nothing installed) */
  b->init_signal_dispositions ();
  s->owner = pthread_self ();
  s->has_owner = 1;
  return s;

 fail:
  bash_session_close (s);
  errno = e ? e : ENOMEM;
  return NULL;
}

static int
api_fd_kept (const int *keep, int nkeep, int fd)
{
  int i;

  for (i = 0; i < nkeep; i++)
    if (keep[i] == fd)
      return 1;
  return 0;
}

static int
api_move_fd (int fd, int minfd)
{
  int nfd = fcntl (fd, F_DUPFD_CLOEXEC, minfd);

  if (nfd < 0)
    return fd;
  close (fd);
  return nfd;
}

/* Runs on the worker thread: closes the descriptors this instance was not
   given, moves its handles out of the script's range and maps the lent
   stdio fds onto 0, 1, 2 of its private table.  Returns the high fd number
   of the completion eventfd. */
static void
api_worker_fds (bash_session *s, Bash *b)
{
  int keep[8], nkeep = 0, lend[3], tmp[3];
  int dfd, k, hi_wake, hi_cwd;
  DIR *d;
  struct dirent *de;

  if (!b->sh_isolate_fds)
    {
      /* the CLI's layout: the worker keeps the host's descriptors and the
	 caller-opened directory handle number, which are the ones the shell
	 would have opened itself in its own fd table (cwd first, then the
	 eventfd).  The wake eventfd also gets a high duplicate: the script can
	 redirect or close the low number it sees (stage 7 kept the low one and
	 a test could clobber it into a blocking descriptor); polling the high
	 copy, the host's low copy still wakes it (same eventfd object). */
      int hi = fcntl (s->wake_fd, F_DUPFD_CLOEXEC, SH_API_WAKE_FD);
      b->sh_api_wake_fd = (hi >= 0) ? hi : s->wake_fd;
      b->sh_cwd_fd = s->cwd_fd;
      return;
    }

  for (k = 0; k < 3; k++)
    {
      lend[k] = (s->io_fd[k] >= 0) ? s->io_fd[k] : k;
      keep[nkeep++] = lend[k];
    }
  keep[nkeep++] = s->wake_fd;
  keep[nkeep++] = s->cwd_fd;

  dfd = openat (AT_FDCWD, "/proc/thread-self/fd", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  if (dfd >= 0)
    {
      d = fdopendir (dfd);
      if (d)
	{
	  while ((de = readdir (d)) != NULL)
	    {
	      char *end;
	      long v;
	      if (de->d_name[0] < '0' || de->d_name[0] > '9')
		continue;
	      v = strtol (de->d_name, &end, 10);
	      if (end == de->d_name || *end != '\0')
		continue;
	      if (v == dfd || api_fd_kept (keep, nkeep, (int)v))
		continue;
	      close ((int)v);
	    }
	  closedir (d);
	}
      else
	close (dfd);
    }

  hi_wake = api_move_fd (s->wake_fd, SH_API_WAKE_FD);
  hi_cwd = api_move_fd (s->cwd_fd, SH_API_CWD_FD);

  /* map the lent stdio fds onto 0, 1, 2 (through temporaries, as the
     sources may be permuted among 0..2 or share numbers) */
  for (k = 0; k < 3; k++)
    tmp[k] = (lend[k] != k) ? fcntl (lend[k], F_DUPFD_CLOEXEC, SH_API_TMP_FD + k) : -1;
  for (k = 0; k < 3; k++)
    if (tmp[k] >= 0)
      {
	dup2 (tmp[k], k);
	close (tmp[k]);
      }
  for (k = 0; k < 3; k++)
    if (lend[k] != k && lend[k] > 2 && lend[k] != hi_wake && lend[k] != hi_cwd)
      close (lend[k]);

  b->sh_api_wake_fd = hi_wake;
  b->sh_cwd_fd = hi_cwd;
}

static void
api_worker (void *arg)
{
  bash_session *s = (bash_session *)arg;
  Bash *b = s->b;
  int status;
  sigset_t all;

  b->sh_thread_glibc_tid_set ();

  /* real signals belong to the host; this thread takes none */
  sigfillset (&all);
  pthread_sigmask (SIG_SETMASK, &all, (sigset_t *)NULL);

  api_worker_fds (s, b);

  status = b->main (s->argc, s->argv, s->env_used);

  if (b->shell_variables)
    b->maybe_make_export_env ();
  if (b->sh_cwd_fd >= 0)
    {
      char *p = b->sh_getcwd ((char *)NULL, 0);
      if (p)
	{
	  free (s->cwd_path);
	  __atomic_store_n (&s->cwd_path, p, __ATOMIC_RELEASE);
	}
    }
  /* version.c's show_shell_version still writes through libc stdout (the
     one place the shell's own code does; the bashversion build tool shares
     it); flush it here, on this thread, so it reaches this instance's fd 1 */
  fflush (stdout);
  fflush (stderr);
  __atomic_store_n (&s->status, status, __ATOMIC_RELEASE);
  __atomic_store_n (&s->thread.finished, 1, __ATOMIC_RELEASE);
  syscall (SYS_futex, &s->thread.finished, 1 /* FUTEX_WAKE */, 1,
	   (const struct timespec *)NULL, (int *)NULL, 0);
}

static int
api_run (bash_session *s, int argc, char **argv, char **env,
	 const bash_io *io, bash_result *out, char *script_owned)
{
  Bash *b = s->b;
  sigset_t mask;
  int k, e;

  if (!s->has_owner || !pthread_equal (s->owner, pthread_self ()))
    {
      free (script_owned);
      errno = EBUSY;
      return -1;
    }
  if (s->ran)
    {
      free (script_owned);
      errno = EALREADY;
      return -1;
    }
  if (argc <= 0 || argv == NULL || argv[0] == NULL)
    {
      free (script_owned);
      errno = EINVAL;
      return -1;
    }
  for (k = 0; k < 3; k++)
    {
      int fd = io ? io->fd[k] : k;
      if (fd < 0)
	fd = k;
      if (fcntl (fd, F_GETFD) < 0)
	{
	  free (script_owned);
	  errno = EBADF;
	  return -1;
	}
      s->io_fd[k] = fd;
    }

  /* the host thread's signal mask is the instance's logical top-level mask */
  pthread_sigmask (SIG_SETMASK, (const sigset_t *)NULL, &mask);
  b->sh_api_mask = mask;
  b->sh_has_api_mask = 1;

  s->argc = argc;
  s->argv = argv;
  s->env_used = env;

  if (b->sh_thread_spawn (&s->thread, api_worker, s) < 0)
    {
      e = errno;
      free (script_owned);
      errno = e;
      return -1;
    }
  s->thread_started = 1;
  s->ran = 1;

  /* the worker publishes the status and returns; the raw thread's exit
     clears t->ctid and futex-wakes this join */
  b->sh_thread_join (&s->thread);
  s->thread_started = 0;
  if (script_owned)
    free (script_owned);
  if (out)
    out->status = __atomic_load_n (&s->status, __ATOMIC_ACQUIRE);
  return 0;
}

BASH_API int
bash_session_run (bash_session *s, const char *script, size_t len,
		  const bash_io *io, bash_result *out)
{
  char *cmd, *argv[4];
  size_t n;

  if (s == NULL || script == NULL)
    {
      errno = EINVAL;
      return -1;
    }
  if (!s->has_owner || !pthread_equal (s->owner, pthread_self ()))
    {
      errno = EBUSY;
      return -1;
    }
  if (s->ran)
    {
      errno = EALREADY;
      return -1;
    }
  n = (len == (size_t)-1) ? strlen (script) : len;
  if (n != (size_t)-1 && memchr (script, '\0', n) != NULL)
    {
      errno = EINVAL;
      return -1;
    }
  cmd = (char *)malloc (n + 1);
  if (cmd == NULL)
    return -1;
  memcpy (cmd, script, n);
  cmd[n] = '\0';
  argv[0] = (char *)"bash";
  argv[1] = (char *)"-c";
  argv[2] = cmd;
  argv[3] = (char *)NULL;
  return api_run (s, 3, argv, s->env, io, out, cmd);
}

BASH_API int
bash_session_main (bash_session *s, int argc, char **argv, char **envp,
		   const bash_io *io, bash_result *out)
{
  char **env = NULL;
  char **use;
  int r;

  if (s == NULL)
    {
      errno = EINVAL;
      return -1;
    }
  if (!s->has_owner || !pthread_equal (s->owner, pthread_self ()))
    {
      errno = EBUSY;
      return -1;
    }
  if (s->ran)
    {
      errno = EALREADY;
      return -1;
    }
  if (envp != NULL)
    {
      env = api_env_copy (envp);
      if (env == NULL && envp[0] != NULL)
	return -1;
      use = env;
    }
  else
    use = s->env;
  r = api_run (s, argc, argv, use, io, out, NULL);
  if (r < 0 && env != NULL)
    api_env_free (env);
  return r;
}

BASH_API int
bash_session_signal (bash_session *s, int sig)
{
  Bash *b;
  int e;

  if (s == NULL || sig <= 0 || sig >= NSIG)
    {
      errno = EINVAL;
      return -1;
    }
  if (__atomic_load_n (&s->closed, __ATOMIC_ACQUIRE))
    {
      errno = EINVAL;
      return -1;
    }
  b = s->b;
  if (b == NULL)
    {
      errno = EINVAL;
      return -1;
    }
  e = errno;
  __atomic_store_n ((int *)&b->sh_sig_pending[sig], 1, __ATOMIC_RELEASE);
  __atomic_store_n (&b->sh_sig_pending_any, 1, __ATOMIC_RELEASE);
  if (s->wake_fd >= 0)
    {
      uint64_t one = 1;
      ssize_t wr = write (s->wake_fd, &one, sizeof one);
      (void)wr;
    }
  errno = e;
  return 0;
}

BASH_API int
bash_session_cwd (bash_session *s, char *buf, size_t len)
{
  const char *p;

  if (s == NULL || buf == NULL)
    {
      errno = EINVAL;
      return -1;
    }
  if (!s->has_owner || !pthread_equal (s->owner, pthread_self ()))
    {
      errno = EBUSY;
      return -1;
    }
  p = __atomic_load_n (&s->cwd_path, __ATOMIC_ACQUIRE);
  if (p == NULL)
    {
      errno = ENOENT;
      return -1;
    }
  if (strlen (p) + 1 > len)
    {
      errno = ERANGE;
      return -1;
    }
  strcpy (buf, p);
  return 0;
}

BASH_API char **
bash_session_exports (bash_session *s)
{
  char **src, **v;
  size_t n = 0, i;

  if (s == NULL || s->b == NULL)
    {
      errno = EINVAL;
      return NULL;
    }
  if (!s->has_owner || !pthread_equal (s->owner, pthread_self ()))
    {
      errno = EBUSY;
      return NULL;
    }
  src = s->b->export_env;
  if (src == NULL)
    {
      v = (char **)calloc (1, sizeof *v);
      if (v == NULL)
	return NULL;
      return v;
    }
  while (src[n])
    n++;
  v = (char **)calloc (n + 1, sizeof *v);
  if (v == NULL)
    return NULL;
  for (i = 0; i < n; i++)
    {
      v[i] = strdup (src[i]);
      if (v[i] == NULL)
	{
	  api_env_free (v);
	  return NULL;
	}
    }
  return v;
}

BASH_API void
bash_session_close (bash_session *s)
{
  Bash *b;

  if (s == NULL)
    return;
  if (s->has_owner && !pthread_equal (s->owner, pthread_self ()))
    return;			/* not the instance's thread: ignored (EBUSY) */
  if (__atomic_exchange_n (&s->closed, 1, __ATOMIC_ACQ_REL))
    return;
  b = s->b;
  if (b != NULL)
    {
      if (s->ran)
	{
	  b->sh_session_shutdown (s->wake_fd);
	  b->clone_dispose ();
	  if (s->env != NULL && s->env != s->env_used)
	    api_env_free (s->env);
	}
      else
	{
	  api_env_free (s->env);
	}
      if (b->sh_vpids)
	free (b->sh_vpids);
      if (b->sh_locale)
	freelocale (b->sh_locale);
      if (b->sh_locale_c)
	freelocale (b->sh_locale_c);
      if (b->sh_tz)
	tzfree (b->sh_tz);
      if (b->sh_tz_utc)
	tzfree (b->sh_tz_utc);
      b->~Bash ();
      free (b);
    }
  else
    api_env_free (s->env);
  if (s->wake_fd >= 0)
    close (s->wake_fd);
  if (s->cwd_fd >= 0)
    close (s->cwd_fd);
  free (s->cwd_path);
  free (s);
}
