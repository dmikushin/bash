/* bash_api.h - the public C API of libbash (stage 8).

   An instance (bash_session) is one bash invocation: create it with a
   configuration (environment, initial directory, umask, how $$ and $PPID
   are answered), run a script or a full argv invocation once, optionally
   query the resulting directory and exported environment, and close it.
   Several sessions may be alive and running concurrently on different
   threads of one process: each runs its shell on its own thread with its
   own file-descriptor table, environment, working directory, umask,
   locale, time zone, signal state and children, so they share no shell
   state.  A crash (a synchronous fault such as SIGSEGV) still kills the
   host process: isolation of faults is not provided (DESIGN.md Q11).

   Threading.  Every call except bash_session_signal must be made on the
   thread that created the session; a call from another thread fails with
   errno EBUSY (a void call cannot report it and is ignored).  A session
   runs one invocation: bash_session_run or bash_session_main may be called
   once, a second call fails with EALREADY.

   Signals (DESIGN.md Q8).  The library installs no process signal handlers
   and changes no process state.  A real signal belongs to the host; the
   host may forward it to the session with bash_session_signal (the only
   call allowed from any thread, and async-signal-safe: it records the
   signal in the instance's pending set and wakes its blocking points).  The
   session's shell code runs on a worker thread that blocks all real
   signals; traps and the default actions run from the pending set. */
#ifndef BASH_API_H
#define BASH_API_H

#include <stddef.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef BASH_API
#  if defined (__GNUC__) || defined (__clang__)
#    define BASH_API __attribute__((visibility("default")))
#  else
#    define BASH_API
#  endif
#endif

/* The opaque instance handle. */
typedef struct bash_session bash_session;

/* Q7: how $$ and $PPID are answered.  BASH_PID_VIRTUAL is the zero value,
   so a zero-initialised bash_config asks for virtual ids, the default: an
   id above the kernel's pid_max, unique within the process, which fails
   visibly instead of naming the host (an external kill $$ cannot reach the
   host, /tmp/x.$$ does not collide between instances).  BASH_PID_REAL gives
   the host process's pid (the thin CLI uses it: it is the only instance). */
typedef enum bash_pid_mode {
  BASH_PID_VIRTUAL = 0,
  BASH_PID_REAL = 1
} bash_pid_mode;

typedef struct bash_config {
  char *const *envp;	/* environment; NULL: the host's environ at creation */
  const char *cwd;	/* initial directory; NULL: the host's cwd at creation */
  int has_umask;	/* nonzero: `umask' is the instance's umask */
  mode_t umask;
  bash_pid_mode pid;	/* $$ */
  bash_pid_mode ppid;	/* $PPID */
  /* Nonzero (the default): the invocation runs on a worker thread whose
     descriptor table holds only the lent/configured fds, with the
     instance's own handles reserved high.  Zero: the worker keeps the
     host's inherited descriptors and places its handles where the shell
     places them (the thin CLI uses this so its fd numbering is the
     process that exec'd bash had). */
  int isolate_fds;
} bash_config;

/* Fill CFG with the defaults: host environ, host cwd, host umask, virtual
   $$ and $PPID. */
BASH_API void bash_config_init (bash_config *cfg);

/* Three real fds lent to the shell as its standard input, output and error
   (virtual 0, 1, 2).  A negative entry keeps the host's fd of that number.
   The fds remain the caller's: the session duplicates them into its own
   table and never closes the caller's copies.  NULL in a call means all
   three host fds 0, 1, 2. */
typedef struct bash_io {
  int fd[3];
} bash_io;

typedef struct bash_result {
  int status;		/* exit status of the invocation (0..255) */
} bash_result;

/* Create a session.  Returns NULL with errno set: EINVAL (bad mode or NULL
   config), ENOENT/ENOTDIR/ENOTCAPABLE (cwd), ENOMEM. */
BASH_API bash_session *bash_session_new (const bash_config *cfg);

/* Run SCRIPT (LEN bytes; LEN == (size_t)-1 means strlen(SCRIPT)) in the
   session, as `bash -c SCRIPT' with $0 = "bash".  Returns 0 with OUT->status
   set (OUT may be NULL), or -1 with errno: EINVAL, EBUSY, EALREADY, EBADF
   (an io fd is not open). */
BASH_API int bash_session_run (bash_session *s, const char *script, size_t len,
			       const bash_io *io, bash_result *out);

/* Run a complete invocation as main(argc, argv, envp) would: option parsing,
   -c, a script file or stdin, --version, etc.  ENVP NULL uses the session's
   configured environment.  Same return convention as bash_session_run. */
BASH_API int bash_session_main (bash_session *s, int argc, char **argv,
				char **envp, const bash_io *io,
				bash_result *out);

/* Forward signal SIG to the session (DESIGN.md Q8).  Any thread; async-
   signal-safe.  Returns 0, or -1 with errno EINVAL for a bad handle/signal. */
BASH_API int bash_session_signal (bash_session *s, int sig);

/* The instance's working directory after the run (or its configured one),
   as an absolute path, copied NUL-terminated into BUF.  Returns 0, or -1
   with errno ERANGE or ENOENT. */
BASH_API int bash_session_cwd (bash_session *s, char *buf, size_t len);

/* The instance's exported environment as a NULL-terminated vector of
   "NAME=value" strings allocated with malloc; release it with
   bash_session_free_env.  Returns NULL with errno set on failure. */
BASH_API char **bash_session_exports (bash_session *s);
BASH_API void bash_session_free_env (char **env);

/* Close the session: signal and join its live clone jobs, release the
   instance and the fds it was given.  NULL is a no-op. */
BASH_API void bash_session_close (bash_session *s);

#ifdef __cplusplus
}
#endif

#endif /* BASH_API_H */
