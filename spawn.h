/* spawn.h - the spawn child (DESIGN.md 6.2, stage 5).

   An external command is started by clone3(CLONE_VM|CLONE_VFORK|CLONE_PIDFD)
   on its own stack: the child is not a fork of the shell but a small body
   that runs raw system calls only (no libc wrapper, no errno in the parent's
   TLS, no malloc, no stdio) and ends in execve or _exit.  What it does
   between clone and exec is described by struct sh_spawn_spec, filled in by
   the caller in shared memory.

   With one instance (stage 5) the spec materialises the process's own state:
   no fd table (the process's fds as they are), no chdir, no umask, no
   rlimits; the shell's signal mask and the dispositions a forked child
   resets to.  Each row of DESIGN.md section 6 fills one more field. */

#ifndef SPAWN_H
#define SPAWN_H

#include <sys/types.h>
#include <signal.h>

#define SH_SPAWN_MAX_FDS 64
#define SH_SPAWN_MAX_SIGS 64
#define SH_SPAWN_MAX_RLIMITS 32
#define SH_SPAWN_STACK_SIZE (64 * 1024)

/* The step a failure was reported from (struct sh_spawn_result.step). */
enum sh_spawn_step {
  SH_SPAWN_STEP_NONE = 0,	/* the child exec'd */
  SH_SPAWN_STEP_CLONE,		/* clone3 itself (reported by sh_spawn) */
  SH_SPAWN_STEP_FDTABLE,	/* moving sources, dup3, closing */
  SH_SPAWN_STEP_CHDIR,		/* fchdir */
  SH_SPAWN_STEP_UMASK,		/* umask */
  SH_SPAWN_STEP_RLIMIT,		/* prlimit64 */
  SH_SPAWN_STEP_SIGMASK,	/* rt_sigprocmask */
  SH_SPAWN_STEP_SIGACTION,	/* rt_sigaction */
  SH_SPAWN_STEP_PGID,		/* setpgid */
  SH_SPAWN_STEP_EXEC		/* execve */
};

/* One entry of the child's fd table: the child ends with target `dst` open
   on what source `src` is open on in the caller (DESIGN.md section 6, fd
   table row).  Sources may collide with targets, and with each other: the
   child moves every source above the highest target first. */
struct sh_spawn_fd {
  int src;
  int dst;
};

/* A signal disposition set in the child: ignore 1 = SIG_IGN, 0 = SIG_DFL. */
struct sh_spawn_sig {
  int signum;
  int ignore;
};

struct sh_spawn_rlimit {
  int resource;
  unsigned long long cur;
  unsigned long long max;
};

struct sh_spawn_spec {
  const char *path;		/* execve's pathname */
  char *const *argv;		/* NULL-terminated */
  char *const *envp;		/* NULL-terminated */

  /* fd table: nfds entries, each {src, dst}; moved is caller-allocated
     scratch of nfds ints (written by the child).  nfds == 0: leave the
     process's fds as they are. */
  const struct sh_spawn_fd *fds;
  int nfds;
  int *moved;
  /* 1: materialise fds[] on top of the inherited process fds (the moved
     copies are closed; nothing else is closed here) */
  int fds_additive;

  /* fd numbers to close in the child regardless of the table (the forked
     child's close_fd_bitmap). */
  const int *close_fds;
  int nclose;

  /* step 4 of DESIGN.md 6.2; < 0 / 0 leave the process's value */
  int chdir_fd;
  int umask_value;		/* < 0: leave */
  const struct sh_spawn_rlimit *rlimits;
  int nrlimits;

  /* signal mask (NULL: leave) and dispositions to set */
  const sigset_t *sigmask;
  const struct sh_spawn_sig *sigs;
  int nsigs;

  int pgrp;			/* 0: leave */
};

struct sh_spawn_result {
  int step;			/* enum sh_spawn_step */
  int err;			/* errno of the failing step */
  pid_t pid;			/* > 0 when clone3 succeeded */
  int pidfd;			/* CLONE_PIDFD descriptor, -1 on failure */
};

/* Spawn and exec.  Returns 0 when clone3 made a child (res->pid; res->step 0
   when it exec'd, else the failing step and errno, the child having exited
   with the status the shell would have used), -1 when clone3 itself failed
   (res->step SH_SPAWN_STEP_CLONE, res->err its errno). */
int sh_spawn (const struct sh_spawn_spec *spec, struct sh_spawn_result *res);

/* The first `len' bytes of PATH, read with raw system calls: the count read
   (0 on an empty file), or -errno.  Used by the script pre-check so that the
   parent's read adds no libc path call to the shell's objects. */
int sh_file_sample (const char *path, char *buf, int len);

#endif /* SPAWN_H */
