/* spawn_test.cc - the spawn child (DESIGN.md 6.2, stage 5) exercised directly.

   ctest `bash-spawn-test`: the fd table with sources that collide with
   targets (a cycle, DESIGN.md section 9 finding 3), the table's closing of
   unmapped numbers, the failure report {step, errno} and the exit status the
   shell maps it to, cwd/umask/rlimit/signal-mask/dispositions, the
   environment, and that the caller's own cwd and fds are untouched.  The
   build's bash suite covers the shell side. */

#include "spawn.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <limits.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>

extern char **environ;

static int failures;
static char self_path[PATH_MAX];

/* The child side of the fd-table test: this same binary, run under the
   table (so no shell is involved; /bin/sh may be dash, whose redirections
   take only single-digit fds).  Prints which of the probed numbers are open,
   then what fds 21, 22 and 20 say. */
static int
child_fd_table (void)
{
  static const int probe[] = { 0, 1, 2, 3, 17, 19, 20, 21, 22, 23, 24, 25 };
  static const int readfds[] = { 21, 22, 20 };
  char out[512], buf[64];
  int i, n = 0;
  ssize_t r;

  for (i = 0; i < (int) (sizeof probe / sizeof probe[0]); i++)
    if (fcntl (probe[i], F_GETFD) != -1)
      n += snprintf (out + n, sizeof out - (size_t) n, "open %d\n", probe[i]);
  if (write (1, out, (size_t) n) < 0)
    return 1;
  for (i = 0; i < 3; i++)
    {
      /* rewind: two targets on one source share its offset, as dup'd fds
         do in a shell */
      lseek (readfds[i], 0, SEEK_SET);
      r = read (readfds[i], buf, sizeof buf);
      if (r > 0 && write (1, buf, (size_t) r) < 0)
	return 1;
    }
  return 0;
}

static void
check (int ok, const char *what)
{
  if (!ok)
    {
      fprintf (stderr, "FAIL: %s\n", what);
      failures++;
    }
}

static int
write_file (const char *path, const char *content)
{
  int fd = open (path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
  if (fd < 0)
    return -1;
  if (write (fd, content, strlen (content)) != (ssize_t) strlen (content))
    {
      close (fd);
      return -1;
    }
  close (fd);
  return 0;
}

static int
read_all (int fd, char *buf, int size)
{
  int n = 0, r;
  while (n < size - 1 && (r = (int) read (fd, buf + n, (size_t) (size - 1 - n))) > 0)
    n += r;
  buf[n] = '\0';
  return n;
}

/* Does the /proc/self/status line `key' have `bit' set in its hex mask? */
static int
status_has_bit (const char *buf, const char *key, unsigned long bit)
{
  const char *p = strstr (buf, key);
  unsigned long v;

  if (!p)
    return 0;
  p += strlen (key);
  while (*p == ' ' || *p == '\t')
    p++;
  v = strtoul (p, NULL, 16);
  return (v & bit) != 0;
}

/* Spawn, wait for the child, return its exit status (or -1). */
static int
run (struct sh_spawn_spec *spec, struct sh_spawn_result *res)
{
  int st;

  if (sh_spawn (spec, res) != 0)
    return -1;
  if (waitpid (res->pid, &st, 0) != res->pid)
    return -1;
  if (res->pidfd >= 0)
    close (res->pidfd);
  return WIFEXITED (st) ? WEXITSTATUS (st) : -2;
}

static void
base_spec (struct sh_spawn_spec *spec, char *const *argv)
{
  memset (spec, 0, sizeof (*spec));
  spec->path = argv[0];
  spec->argv = argv;
  spec->envp = environ;
  spec->chdir_fd = -1;
  spec->umask_value = -1;
}

static void
test_fd_table (const char *dir)
{
  char a[PATH_MAX], b[PATH_MAX], c[PATH_MAX], buf[4096];
  char *argv[4];
  struct sh_spawn_spec spec;
  struct sh_spawn_result res;
  struct sh_spawn_fd fds[4];
  int moved[4], p[2], fa, fb, fc, st;

  snprintf (a, sizeof a, "%s/a", dir);
  snprintf (b, sizeof b, "%s/b", dir);
  snprintf (c, sizeof c, "%s/c", dir);
  check (write_file (a, "A\n") == 0 && write_file (b, "B\n") == 0 &&
	 write_file (c, "C\n") == 0, "write table files");

  fa = open (a, O_RDONLY);
  fb = open (b, O_RDONLY);
  fc = open (c, O_RDONLY);
  check (fa >= 0 && fb >= 0 && fc >= 0, "open table files");
  check (dup2 (fa, 20) == 20 && dup2 (fb, 21) == 21 && dup2 (fc, 22) == 22,
	 "place sources at 20, 21, 22");
  close (fa); close (fb); close (fc);
  check (pipe (p) == 0, "pipe");

  /* a cycle: every source is another entry's target (20->21, 21->22,
     22->20); the pipe write end is the fourth source */
  fds[0].src = 20; fds[0].dst = 21;
  fds[1].src = 21; fds[1].dst = 22;
  fds[2].src = 22; fds[2].dst = 20;
  fds[3].src = p[1]; fds[3].dst = 1;

  argv[0] = self_path;
  argv[1] = (char *) "child-fd-table";
  argv[2] = NULL;
  base_spec (&spec, argv);
  spec.fds = fds;
  spec.nfds = 4;
  spec.moved = moved;

  st = run (&spec, &res);
  close (p[1]);
  read_all (p[0], buf, sizeof buf);
  close (p[0]);
  close (20); close (21); close (22);

  check (st == 0 && res.step == 0, "fd table: child exits 0");
  /* 21 <- old 20 (A), 22 <- old 21 (B), 20 <- old 22 (C); the table's
     unmapped numbers below its top and everything above are closed */
  check (strcmp (buf, "open 1\nopen 20\nopen 21\nopen 22\nA\nB\nC\n") == 0,
	 "fd table: cycle materialised, other fds closed");
  if (strcmp (buf, "open 1\nopen 20\nopen 21\nopen 22\nA\nB\nC\n") != 0)
    fprintf (stderr, "  got: %s\n", buf);
}

static void
test_failures (const char *dir)
{
  char txt[PATH_MAX], nox[PATH_MAX];
  char *argv[3];
  struct sh_spawn_spec spec;
  struct sh_spawn_result res;
  int st, fd;

  /* not found */
  argv[0] = (char *) "/nonexistent-dir-spawn-test/cmd";
  argv[1] = NULL;
  base_spec (&spec, argv);
  st = run (&spec, &res);
  check (st == 127 && res.step == SH_SPAWN_STEP_EXEC && res.err == ENOENT,
	 "exec failure ENOENT: step EXEC, exit status 127");

  /* a directory */
  argv[0] = (char *) "/";
  base_spec (&spec, argv);
  st = run (&spec, &res);
  check (st == 126 && res.step == SH_SPAWN_STEP_EXEC && res.err == EACCES,
	 "exec failure EACCES (directory): step EXEC, exit status 126");

  /* a file without the execute bit */
  snprintf (nox, sizeof nox, "%s/nox", dir);
  check (write_file (nox, "x\n") == 0, "write nox");
  argv[0] = nox;
  base_spec (&spec, argv);
  st = run (&spec, &res);
  check (st == 126 && res.step == SH_SPAWN_STEP_EXEC && res.err == EACCES,
	 "exec failure EACCES (not executable): exit status 126");

  /* a text file with the execute bit, no #!: the kernel says ENOEXEC; the
     shell runs it as a script on the fork path, decided before the spawn
     (shell_script_file) - the child itself reports ENOEXEC and exits 126 */
  snprintf (txt, sizeof txt, "%s/txt", dir);
  check (write_file (txt, "echo should-not-run-here\n") == 0 &&
	 chmod (txt, 0700) == 0, "write txt");
  argv[0] = txt;
  base_spec (&spec, argv);
  st = run (&spec, &res);
  check (st == 126 && res.step == SH_SPAWN_STEP_EXEC && res.err == ENOEXEC,
	 "exec failure ENOEXEC: reported with 126");

  /* a failure before exec: fchdir of a bad fd */
  argv[0] = (char *) "/bin/true";
  argv[1] = NULL;
  base_spec (&spec, argv);
  spec.chdir_fd = 999;
  st = run (&spec, &res);
  check (st == 126 && res.step == SH_SPAWN_STEP_CHDIR && res.err == EBADF,
	 "fchdir failure: step CHDIR, errno EBADF, exit status 126");

  (void) fd;
}

static void
test_state (const char *dir)
{
  char sub[PATH_MAX], cwd[PATH_MAX], buf[4096];
  char *argv[4];
  struct sh_spawn_spec spec;
  struct sh_spawn_result res;
  struct sh_spawn_fd fds[2];
  struct sh_spawn_sig sig;
  struct sh_spawn_rlimit rl;
  struct rlimit oldlim;
  sigset_t s, oldmask;
  int moved[2], p[2], dfd, st;
  struct sigaction before_usr1, after_usr1;
  static char out[4096];

  /* environment and argv */
  argv[0] = (char *) "/bin/sh";
  argv[1] = (char *) "-c";
  argv[2] = (char *) "echo $SPAWN_TEST_VAR";
  argv[3] = NULL;
  base_spec (&spec, argv);
  {
    static char e1[] = "SPAWN_TEST_VAR=spawned";
    static char *env[] = { e1, NULL };
    spec.envp = (char *const *) env;
    check (pipe (p) == 0, "pipe env");
    fds[0].src = p[1]; fds[0].dst = 1;
    spec.fds = fds; spec.nfds = 1; spec.moved = moved;
    st = run (&spec, &res);
    close (p[1]);
    read_all (p[0], buf, sizeof buf);
    close (p[0]);
    check (st == 0 && strcmp (buf, "spawned\n") == 0, "envp reaches the child");
  }

  /* chdir_fd: the child starts in the given directory, the parent's cwd
     does not change */
  snprintf (sub, sizeof sub, "%s/sub", dir);
  check (mkdir (sub, 0700) == 0, "mkdir sub");
  check (getcwd (cwd, sizeof cwd) != NULL, "getcwd");
  dfd = open (sub, O_RDONLY | O_DIRECTORY);
  check (dfd >= 0, "open sub");
  argv[0] = (char *) "/bin/pwd";
  argv[1] = NULL;
  base_spec (&spec, argv);
  spec.chdir_fd = dfd;
  check (pipe (p) == 0, "pipe pwd");
  fds[0].src = p[1]; fds[0].dst = 1;
  fds[1].src = dfd; fds[1].dst = dfd;	/* keep the directory fd open */
  spec.fds = fds; spec.nfds = 2; spec.moved = moved;
  st = run (&spec, &res);
  close (p[1]);
  read_all (p[0], out, sizeof out);
  close (p[0]);
  close (dfd);
  {
    char want[PATH_MAX + 2];
    snprintf (want, sizeof want, "%s\n", sub);
    check (st == 0 && strcmp (out, want) == 0, "chdir_fd: child cwd is the directory");
  }
  {
    char now[PATH_MAX];
    check (getcwd (now, sizeof now) != NULL && strcmp (now, cwd) == 0,
	   "chdir_fd: parent cwd unchanged");
  }

  /* umask */
  {
    mode_t before = umask (0);
    umask (before);
    argv[0] = (char *) "/bin/sh";
  argv[1] = (char *) "-c";
  argv[2] = (char *) "umask";
  argv[3] = NULL;
  base_spec (&spec, argv);
  spec.umask_value = 0027;
  check (pipe (p) == 0, "pipe umask");
  fds[0].src = p[1]; fds[0].dst = 1;
  spec.fds = fds; spec.nfds = 1; spec.moved = moved;
  st = run (&spec, &res);
  close (p[1]);
  read_all (p[0], buf, sizeof buf);
  close (p[0]);
  check (st == 0 && strcmp (buf, "0027\n") == 0, "umask applied in the child");
  {
    mode_t m = umask (0);
    umask (m);
    check (m == before, "parent umask untouched");
  }
  }

  /* rlimits */
  argv[0] = (char *) "/bin/sh";
  argv[1] = (char *) "-c";
  argv[2] = (char *) "ulimit -n";
  argv[3] = NULL;
  base_spec (&spec, argv);
  rl.resource = RLIMIT_NOFILE;
  rl.cur = 64;
  rl.max = 64;
  spec.rlimits = &rl;
  spec.nrlimits = 1;
  check (pipe (p) == 0, "pipe rlimit");
  fds[0].src = p[1]; fds[0].dst = 1;
  spec.fds = fds; spec.nfds = 1; spec.moved = moved;
  st = run (&spec, &res);
  close (p[1]);
  read_all (p[0], buf, sizeof buf);
  close (p[0]);
  check (st == 0 && strcmp (buf, "64\n") == 0, "rlimit applied in the child");
  check (getrlimit (RLIMIT_NOFILE, &oldlim) == 0 && oldlim.rlim_cur != 64,
	 "parent rlimit untouched");

  /* signal mask and dispositions: SIGUSR1 blocked in the child; ignored in
     the child; the parent's mask and dispositions untouched */
  sigaction (SIGUSR1, NULL, &before_usr1);
  sigemptyset (&s);
  sigaddset (&s, SIGUSR1);
  argv[0] = (char *) "/bin/grep";
  argv[1] = (char *) "SigBlk";
  argv[2] = (char *) "/proc/self/status";
  argv[3] = NULL;
  base_spec (&spec, argv);
  spec.sigmask = &s;
  check (pipe (p) == 0, "pipe sigblk");
  fds[0].src = p[1]; fds[0].dst = 1;
  spec.fds = fds; spec.nfds = 1; spec.moved = moved;
  st = run (&spec, &res);
  close (p[1]);
  read_all (p[0], buf, sizeof buf);
  close (p[0]);
  /* SIGUSR1 = 10, bit 9: 0x200 (other bits depend on the environment) */
  check (st == 0 && status_has_bit (buf, "SigBlk:", 0x200UL),
	 "signal mask applied in the child");
  sigprocmask (SIG_BLOCK, NULL, &oldmask);
  check (!sigismember (&oldmask, SIGUSR1), "parent signal mask untouched");

  sig.ignore = 1;
  sig.signum = SIGUSR1;
  argv[0] = (char *) "/bin/grep";
  argv[1] = (char *) "SigIgn";
  argv[2] = (char *) "/proc/self/status";
  argv[3] = NULL;
  base_spec (&spec, argv);
  spec.sigs = &sig;
  spec.nsigs = 1;
  check (pipe (p) == 0, "pipe sigign");
  fds[0].src = p[1]; fds[0].dst = 1;
  spec.fds = fds; spec.nfds = 1; spec.moved = moved;
  st = run (&spec, &res);
  close (p[1]);
  read_all (p[0], buf, sizeof buf);
  close (p[0]);
  check (st == 0 && status_has_bit (buf, "SigIgn:", 0x200UL),
	 "SIG_IGN applied in the child");
  sigaction (SIGUSR1, NULL, &after_usr1);
  check (after_usr1.sa_handler == before_usr1.sa_handler,
	 "parent SIGUSR1 disposition untouched");
}

/* nfds == 0 (the process's fds as they are), the explicit close list, two
   targets on one source (2>&1-style), and a #! file whose interpreter is
   missing.  Output is captured by redirecting this process's stdout around
   the spawn when the child has no fd table. */
static void
test_inherit_and_close (const char *dir)
{
  struct sh_spawn_spec spec;
  struct sh_spawn_result res;
  struct sh_spawn_fd fds[3];
  char argv0[PATH_MAX], shebang[PATH_MAX], a[PATH_MAX], buf[4096];
  char *argv[3];
  int p[2], q[2], saved, moved[3], st, fd, close17;

  argv[0] = argv0;
  strcpy (argv0, self_path);
  argv[1] = (char *) "child-fd-table";
  argv[2] = NULL;

  fd = open ("/dev/null", O_RDONLY);
  check (fd >= 0 && dup2 (fd, 17) == 17, "place fd 17");
  if (fd != 17)
    close (fd);

  /* nfds == 0: the child keeps the process's fds as they are */
  check (pipe (q) == 0, "pipe q");
  saved = dup (1);
  dup2 (q[1], 1);
  base_spec (&spec, argv);
  st = run (&spec, &res);
  dup2 (saved, 1); close (saved); close (q[1]);
  read_all (q[0], buf, sizeof buf); close (q[0]);
  check (st == 0 && strstr (buf, "open 1\n") != NULL &&
	 strstr (buf, "open 17\n") != NULL,
	 "nfds 0: the child inherits the process's fds");

  /* explicit close list: fd 17 is closed in the child */
  close17 = 17;
  check (pipe (q) == 0, "pipe q");
  saved = dup (1);
  dup2 (q[1], 1);
  base_spec (&spec, argv);
  spec.close_fds = &close17;
  spec.nclose = 1;
  st = run (&spec, &res);
  dup2 (saved, 1); close (saved); close (q[1]);
  read_all (q[0], buf, sizeof buf); close (q[0]);
  check (st == 0 && strstr (buf, "open 17\n") == NULL &&
	 strstr (buf, "open 1\n") != NULL,
	 "close_fds: the named fd is closed in the child");
  close (17);

  /* two targets on one source: both read the same file */
  snprintf (a, sizeof a, "%s/a", dir);
  fd = open (a, O_RDONLY);
  check (fd >= 0 && dup2 (fd, 20) == 20, "place source 20");
  if (fd != 20)
    close (fd);
  fds[0].src = 20; fds[0].dst = 21;
  fds[1].src = 20; fds[1].dst = 22;
  check (pipe (q) == 0, "pipe dup");
  fds[2].src = q[1]; fds[2].dst = 1;
  base_spec (&spec, argv);
  spec.fds = fds; spec.nfds = 3; spec.moved = moved;
  st = run (&spec, &res);
  close (q[1]);
  read_all (q[0], buf, sizeof buf); close (q[0]);
  close (20);
  check (st == 0 && strcmp (buf, "open 1\nopen 21\nopen 22\nA\nA\n") == 0,
	 "two targets on one source");
  if (strcmp (buf, "open 1\nopen 21\nopen 22\nA\nA\n") != 0)
    fprintf (stderr, "  got: %s\n", buf);

  /* a #! file whose interpreter does not exist: ENOENT, status 126 (what
     shell_exec_error() returns for the same errno) */
  snprintf (shebang, sizeof shebang, "%s/sb", dir);
  check (write_file (shebang, "#!/nonexistent-interp-spawn-test\ntrue\n") == 0 &&
	 chmod (shebang, 0700) == 0, "write shebang script");
  argv[0] = shebang; argv[1] = NULL;
  base_spec (&spec, argv);
  st = run (&spec, &res);
  check (st == 126 && res.step == SH_SPAWN_STEP_EXEC && res.err == ENOENT,
	 "#! file with a missing interpreter: ENOENT reported as 126");
}

int
main (int argc, char **argv)
{
  char dir[] = "/tmp/bash-spawn-test-XXXXXX";
  char f1[PATH_MAX], f2[PATH_MAX];
  ssize_t sl;

  if (argc > 1 && strcmp (argv[1], "child-fd-table") == 0)
    return child_fd_table ();
  sl = readlink ("/proc/self/exe", self_path, sizeof self_path - 1);
  if (sl <= 0)
    {
      perror ("readlink /proc/self/exe");
      return 1;
    }
  self_path[sl] = '\0';

  if (!mkdtemp (dir))
    {
      perror ("mkdtemp");
      return 1;
    }
  snprintf (f1, sizeof f1, "%s/out1", dir);
  snprintf (f2, sizeof f2, "%s/out2", dir);
  write_file (f1, "1");
  write_file (f2, "2");

  test_fd_table (dir);
  test_inherit_and_close (dir);
  test_failures (dir);
  test_state (dir);

  unlink (f1); unlink (f2);
  rmdir (dir);

  if (failures)
    {
      fprintf (stderr, "%d failure(s)\n", failures);
      return 1;
    }
  printf ("spawn tests ok\n");
  return 0;
}
