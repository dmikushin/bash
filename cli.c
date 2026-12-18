/* cli.c - the thin CLI: one bash session through the public API (stage 8).

   The CLI is a host of libbash like any embedder: it creates one session
   whose $$ and $PPID are the real process ids (Q7: the only instance in
   its process, so POSIX $$ is exact), lends it its own fds 0/1/2, installs
   one process signal dispatcher that forwards real signals to the session
   with bash_session_signal (Q8: the library installs no handlers), runs the
   invocation and returns its exit status. */

#include "bash_api.h"

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static volatile bash_session *cli_session;

static void
cli_signal_dispatcher (int sig)
{
  bash_session *s = (bash_session *)cli_session;
  if (s != (bash_session *)NULL)
    bash_session_signal (s, sig);
}

/* The host's half of Q8: forward the process's signals to its one session. */
static void
cli_install_signals (bash_session *s)
{
  struct sigaction sa, act;
  int sig;

  cli_session = s;
  for (sig = 1; sig < NSIG; sig++)
    {
      if (sig == SIGKILL || sig == SIGSTOP)
	continue;
      if (sigaction (sig, (const struct sigaction *)NULL, &sa) < 0)
	continue;
      if (sig == SIGCHLD)
	continue;		/* no SIGCHLD handler: children are waited on by pidfd/epoll */
      if (sig == SIGURG || sig == SIGWINCH || sig == SIGCONT)
	continue;		/* default action is ignore */
      memset (&act, 0, sizeof act);
      act.sa_handler = cli_signal_dispatcher;
      sigemptyset (&act.sa_mask);
      act.sa_flags = 0;
      sigaction (sig, &act, (struct sigaction *)NULL);
    }
}

#if defined (NO_MAIN_ENV_ARG)
int
main (int argc, char **argv)
{
  bash_config cfg;
  bash_session *s;
  bash_result res;
  int rc;

  bash_config_init (&cfg);
  cfg.isolate_fds = 0;
  cfg.pid = BASH_PID_REAL;
  cfg.ppid = BASH_PID_REAL;
  s = bash_session_new (&cfg);
  if (s == (bash_session *)NULL)
    {
      perror ("bash");
      return 127;
    }
  cli_install_signals (s);
  memset (&res, 0, sizeof res);
  rc = bash_session_main (s, argc, argv, (char **)NULL, (const bash_io *)NULL, &res);
  bash_session_close (s);
  return (rc == 0) ? res.status : 1;
}
#else
int
main (int argc, char **argv, char **env)
{
  bash_config cfg;
  bash_session *s;
  bash_result res;
  int rc;

  bash_config_init (&cfg);
  cfg.envp = env;
  cfg.isolate_fds = 0;
  cfg.pid = BASH_PID_REAL;
  cfg.ppid = BASH_PID_REAL;
  s = bash_session_new (&cfg);
  if (s == (bash_session *)NULL)
    {
      perror ("bash");
      return 127;
    }
  cli_install_signals (s);
  memset (&res, 0, sizeof res);
  rc = bash_session_main (s, argc, argv, (char **)NULL, (const bash_io *)NULL, &res);
  bash_session_close (s);
  return (rc == 0) ? res.status : 1;
}
#endif
