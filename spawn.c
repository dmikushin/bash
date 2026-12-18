/* spawn.c - the spawn child (DESIGN.md 6.2, stage 5).

   This file is compiled as C++ like the rest of the shell, with exceptions
   and RTTI off.  Nothing here calls libc: the parent's side reaches the
   kernel through sh_sys6(), the child (which shares the parent's address
   space, CLONE_VM) runs raw system calls only, as DESIGN.md 6.2 requires -
   a libc wrapper would write errno in the parent's TLS and could take a
   malloc or stdio lock the suspended parent holds. */

#include "spawn.h"

#include <sys/syscall.h>
#include <errno.h>

/* Raw constants (no libc wrapper is used around the system calls). */
#ifndef SYS_clone3
#  define SYS_clone3 435
#endif
#ifndef SYS_close_range
#  define SYS_close_range 436
#endif
#ifndef SYS_dup3
#  define SYS_dup3 292
#endif
#ifndef SYS_rt_sigprocmask
#  define SYS_rt_sigprocmask 14
#endif
#ifndef SYS_rt_sigaction
#  define SYS_rt_sigaction 13
#endif
#ifndef SYS_prlimit64
#  define SYS_prlimit64 302
#endif
#ifndef SYS_execve
#  define SYS_execve 59
#endif
#ifndef SYS_exit_group
#  define SYS_exit_group 231
#endif
#ifndef SYS_mmap
#  define SYS_mmap 9
#endif
#ifndef SYS_munmap
#  define SYS_munmap 11
#endif
#ifndef SYS_setpgid
#  define SYS_setpgid 109
#endif
#ifndef SYS_fchdir
#  define SYS_fchdir 81
#endif
#ifndef SYS_umask
#  define SYS_umask 95
#endif
#ifndef SYS_fcntl
#  define SYS_fcntl 72
#endif
#ifndef SYS_close
#  define SYS_close 3
#endif
#ifndef SYS_openat
#  define SYS_openat 257
#endif
#ifndef SYS_read
#  define SYS_read 0
#endif

#define SH_CLONE_VM 0x00000100
#define SH_CLONE_PIDFD 0x00001000
#define SH_CLONE_VFORK 0x00004000
#define SH_SIGCHLD 17
#define SH_F_DUPFD 0
#define SH_SIG_DFL 0
#define SH_SIG_IGN 1
#define SH_SIG_SETMASK 2
#define SH_SIGSETSIZE 8
#define SH_AT_FDCWD (-100)
#define SH_O_RDONLY 0
#define SH_PROT_READ 1
#define SH_PROT_WRITE 2
#define SH_MAP_PRIVATE 0x02
#define SH_MAP_ANONYMOUS 0x20
#define SH_MAP_STACK 0x20000
#define SH_HASH_BANG_BUFSIZ 128

#if !defined(__x86_64__)
#  error "spawn.c: the clone3 child trampoline is written for x86-64 only"
#endif

/* One raw system call; a negative return in [-4095, -1] is -errno. */
static inline long
sh_sys6 (long nr, long a1, long a2, long a3, long a4, long a5, long a6)
{
  long ret;
  register long r10 __asm__ ("r10") = a4;
  register long r8 __asm__ ("r8") = a5;
  register long r9 __asm__ ("r9") = a6;
  __asm__ __volatile__ ("syscall"
			: "=a" (ret)
			: "a" (nr), "D" (a1), "S" (a2), "d" (a3),
			  "r" (r10), "r" (r8), "r" (r9)
			: "rcx", "r11", "memory");
  return ret;
}

static inline int
sh_sys_failed (long r)
{
  return ((unsigned long) r) >= ((unsigned long) -4095);
}

/* clone3(CLONE_VM|CLONE_VFORK|CLONE_PIDFD) on stack_top: returns the child's
   pid to the parent, a negative errno on failure; in the child switches to
   the new stack and calls fn (arg), which does not return.  r12-r15 survive
   the syscall, which is what carries fn and arg across it. */
extern "C" long
sh_clone3_spawn (void *clone_args, void *stack_top, void (*fn) (void *), void *arg);

__asm__ (
".text\n\t"
".globl sh_clone3_spawn\n\t"
".type sh_clone3_spawn, @function\n\t"
"sh_clone3_spawn:\n\t"
"pushq %r12\n\t"
"pushq %r13\n\t"
"pushq %r14\n\t"
"pushq %r15\n\t"
"movq %rcx, %r12\n\t"
"movq %rdx, %r13\n\t"
"movq %rsi, %r14\n\t"
"movq %rdi, %r15\n\t"
"movq %r15, %rdi\n\t"
"movl $88, %esi\n\t"
"movl $435, %eax\n\t"
"syscall\n\t"
/* -ENOSYS: an old kernel, or a seccomp filter that answers clone3 with
   ENOSYS (the Docker builder's default profile does, measured with the
   host's Docker 29): fall back to the raw clone(2) with the same flags
   (CLONE_VM|CLONE_VFORK|SIGCHLD = 0x4111), on the same stack; no pidfd
   then (res->pidfd stays -1). */
"cmpq $-38, %rax\n\t"
"jne 1f\n\t"
"movl $0x4111, %edi\n\t"
"movq %r14, %rsi\n\t"
"xorl %edx, %edx\n\t"
"xorl %r10d, %r10d\n\t"
"xorl %r8d, %r8d\n\t"
"movl $56, %eax\n\t"
"syscall\n\t"
"1:\n\t"
"testq %rax, %rax\n\t"
"jne 2f\n\t"
"movq %r14, %rsp\n\t"
"xorl %ebp, %ebp\n\t"
"movq %r12, %rdi\n\t"
"call *%r13\n\t"
"movl %eax, %edi\n\t"
"movl $231, %eax\n\t"
"syscall\n\t"
"hlt\n\t"
"2:\n\t"
"popq %r15\n\t"
"popq %r14\n\t"
"popq %r13\n\t"
"popq %r12\n\t"
"ret\n\t"
".size sh_clone3_spawn, .-sh_clone3_spawn\n\t"
);

struct sh_spawn_call {
  const struct sh_spawn_spec *spec;
  struct sh_spawn_result *res;
};

/* Kernel struct sigaction as rt_sigaction takes it on x86-64. */
struct sh_k_sigaction {
  void *handler;
  unsigned long flags;
  void *restorer;
  unsigned long mask;
};

/* Called in the child on its own stack: raw system calls only. */
static void
sh_spawn_child (void *arg)
{
  struct sh_spawn_call *call = (struct sh_spawn_call *) arg;
  const struct sh_spawn_spec *sp = call->spec;
  struct sh_spawn_result *res = call->res;
  long r;
  int i, fd;

  /* 1-3. fd table.  With no table (stage 5) the child keeps the process's
     fds as they are; only the explicit closes apply. */
  if (sp->nfds > 0)
    {
      int high = 0;

      for (i = 0; i < sp->nfds; i++)
	if (sp->fds[i].dst + 1 > high)
	  high = sp->fds[i].dst + 1;

      /* sources above every target, so no dup3 overwrites a source that a
         later entry still needs (DESIGN.md 6.2 step 1) */
      for (i = 0; i < sp->nfds; i++)
	{
	  r = sh_sys6 (SYS_fcntl, sp->fds[i].src, SH_F_DUPFD, high, 0, 0, 0);
	  if (sh_sys_failed (r))
	    {
	      res->step = SH_SPAWN_STEP_FDTABLE;
	      res->err = (int) -r;
	      goto fail;
	    }
	  sp->moved[i] = (int) r;
	}
      for (i = 0; i < sp->nfds; i++)
	{
	  r = sh_sys6 (SYS_dup3, sp->moved[i], sp->fds[i].dst, 0, 0, 0, 0);
	  if (sh_sys_failed (r))
	    {
	      res->step = SH_SPAWN_STEP_FDTABLE;
	      res->err = (int) -r;
	      goto fail;
	    }
	}
      if (sp->fds_additive)
	{
	  /* stage 6: the table goes on top of the inherited fds (the shadow
	     stdio {A->0,B->1,C->2}); only the moved copies are closed here.
	     The sources themselves are close-on-exec and go at execve; every
	     other fd stays as the process has it. */
	  for (i = 0; i < sp->nfds; i++)
	    sh_sys6 (SYS_close, sp->moved[i], 0, 0, 0, 0, 0);
	}
      else
	{
	  /* the moved copies and everything above the table's top.  On a
	     kernel without close_range (ENOSYS) the loop below closes
	     high..high+1023; an fd above that is left open then (the stage-5
	     caller has no table at all, so this is the unit test's path only). */
	  r = sh_sys6 (SYS_close_range, high, 0xffffffffL, 0, 0, 0, 0);
	  if (sh_sys_failed (r) && (int) -r == ENOSYS)
	    for (fd = high; fd < high + 1024; fd++)
	      sh_sys6 (SYS_close, fd, 0, 0, 0, 0, 0);
	  /* the numbers below the top the table does not name */
	  for (fd = 0; fd < high; fd++)
	    {
	      int mapped = 0;

	      for (i = 0; i < sp->nfds; i++)
		if (sp->fds[i].dst == fd)
		  {
		    mapped = 1;
		    break;
		  }
	      if (mapped == 0)
		sh_sys6 (SYS_close, fd, 0, 0, 0, 0, 0);
	    }
	}
    }

  for (i = 0; i < sp->nclose; i++)
    {
      int mapped = 0;

      for (fd = 0; fd < sp->nfds; fd++)	/* target numbers are kept */
	if (sp->fds[fd].dst == sp->close_fds[i])
	  {
	    mapped = 1;
	    break;
	  }
      if (mapped == 0)
	sh_sys6 (SYS_close, sp->close_fds[i], 0, 0, 0, 0, 0);
    }

  /* 4. cwd, umask, rlimits */
  if (sp->chdir_fd >= 0)
    {
      r = sh_sys6 (SYS_fchdir, sp->chdir_fd, 0, 0, 0, 0, 0);
      if (sh_sys_failed (r))
	{
	  res->step = SH_SPAWN_STEP_CHDIR;
	  res->err = (int) -r;
	  goto fail;
	}
    }
  if (sp->umask_value >= 0)
    sh_sys6 (SYS_umask, sp->umask_value, 0, 0, 0, 0, 0);
  for (i = 0; i < sp->nrlimits; i++)
    {
      unsigned long long lim[2];

      lim[0] = sp->rlimits[i].cur;
      lim[1] = sp->rlimits[i].max;
      r = sh_sys6 (SYS_prlimit64, 0, sp->rlimits[i].resource, (long) lim,
		   0, 0, 0);
      if (sh_sys_failed (r))
	{
	  res->step = SH_SPAWN_STEP_RLIMIT;
	  res->err = (int) -r;
	  goto fail;
	}
    }

  /* 5. the signal mask and dispositions of a forked child: the shell's
     top-level mask, and each disposition the parent computed. */
  if (sp->sigmask)
    {
      r = sh_sys6 (SYS_rt_sigprocmask, SH_SIG_SETMASK, (long) sp->sigmask,
		   0, SH_SIGSETSIZE, 0, 0);
      if (sh_sys_failed (r))
	{
	  res->step = SH_SPAWN_STEP_SIGMASK;
	  res->err = (int) -r;
	  goto fail;
	}
    }
  for (i = 0; i < sp->nsigs; i++)
    {
      struct sh_k_sigaction act;

      act.handler = (void *) (long) (sp->sigs[i].ignore ? SH_SIG_IGN : SH_SIG_DFL);
      act.flags = 0;
      act.restorer = 0;
      act.mask = 0;
      r = sh_sys6 (SYS_rt_sigaction, sp->sigs[i].signum, (long) &act, 0,
		   SH_SIGSETSIZE, 0, 0);
      if (sh_sys_failed (r))
	{
	  res->step = SH_SPAWN_STEP_SIGACTION;
	  res->err = (int) -r;
	  goto fail;
	}
    }

  /* 6. process group */
  if (sp->pgrp > 0)
    {
      r = sh_sys6 (SYS_setpgid, 0, sp->pgrp, 0, 0, 0, 0);
      if (sh_sys_failed (r))
	{
	  res->step = SH_SPAWN_STEP_PGID;
	  res->err = (int) -r;
	  goto fail;
	}
    }

  /* 7. execve */
  r = sh_sys6 (SYS_execve, (long) sp->path, (long) sp->argv, (long) sp->envp,
	       0, 0, 0);
  /* Not reached on success.  The status is the one shell_exec_error() in the
     parent computes for the same errno: 127 for ENOENT, except a "#!" file
     whose interpreter is missing (a file starting "#!"), which is 126. */
  res->step = SH_SPAWN_STEP_EXEC;
  res->err = (int) -r;
  {
    int status = 126;

    if (res->err == ENOENT)
      {
	char sample[SH_HASH_BANG_BUFSIZ];
	long f;

	status = 127;
	f = sh_sys6 (SYS_openat, SH_AT_FDCWD, (long) sp->path, SH_O_RDONLY,
		     0, 0, 0);
	if (!sh_sys_failed (f))
	  {
	    long n = sh_sys6 (SYS_read, f, (long) sample, sizeof sample, 0, 0, 0);
	    sh_sys6 (SYS_close, f, 0, 0, 0, 0, 0);
	    if (n > 2 && sample[0] == '#' && sample[1] == '!')
	      status = 126;
	  }
      }
    sh_sys6 (SYS_exit_group, status, 0, 0, 0, 0, 0);
  }

 fail:
  sh_sys6 (SYS_exit_group, 126, 0, 0, 0, 0, 0);
  for (;;)
    ;
}

int
sh_file_sample (const char *path, char *buf, int len)
{
  long fd, n;

  fd = sh_sys6 (SYS_openat, SH_AT_FDCWD, (long) path, SH_O_RDONLY, 0, 0, 0);
  if (sh_sys_failed (fd))
    return ((int) -fd);
  n = sh_sys6 (SYS_read, fd, (long) buf, len, 0, 0, 0);
  sh_sys6 (SYS_close, fd, 0, 0, 0, 0, 0);
  if (sh_sys_failed (n))
    return ((int) -n);
  return ((int) n);
}

int
sh_spawn (const struct sh_spawn_spec *spec, struct sh_spawn_result *res)
{
  struct sh_spawn_call call;
  unsigned long long args[11];
  volatile int pidfd;
  long stack, r;
  unsigned long top;
  int i;

  res->step = 0;
  res->err = 0;
  res->pid = -1;
  res->pidfd = -1;
  pidfd = -1;

  stack = sh_sys6 (SYS_mmap, 0, SH_SPAWN_STACK_SIZE,
		   SH_PROT_READ | SH_PROT_WRITE,
		   SH_MAP_PRIVATE | SH_MAP_ANONYMOUS | SH_MAP_STACK, -1, 0);
  if (sh_sys_failed (stack))
    {
      res->step = SH_SPAWN_STEP_CLONE;
      res->err = (int) -stack;
      return -1;
    }
  top = ((unsigned long) stack + SH_SPAWN_STACK_SIZE) & ~15UL;

  call.spec = spec;
  call.res = res;
  for (i = 0; i < 11; i++)
    args[i] = 0;
  args[0] = SH_CLONE_VM | SH_CLONE_VFORK | SH_CLONE_PIDFD;
  args[1] = (unsigned long) &pidfd;	/* clone3 writes the pidfd here */
  args[4] = SH_SIGCHLD;			/* exit_signal: a waitable child */
  args[5] = (unsigned long) top;	/* stack */
  args[6] = SH_SPAWN_STACK_SIZE;	/* stack_size: the kernel refuses 0 */

  r = sh_clone3_spawn ((void *) args, (void *) top, sh_spawn_child, &call);
  if (sh_sys_failed (r))
    {
      res->step = SH_SPAWN_STEP_CLONE;
      res->err = (int) -r;
      sh_sys6 (SYS_munmap, stack, SH_SPAWN_STACK_SIZE, 0, 0, 0, 0);
      return -1;
    }

  /* the parent: the child has exec'd (res->step 0) or exited after a failed
     step (res->step set in the shared result) */
  sh_sys6 (SYS_munmap, stack, SH_SPAWN_STACK_SIZE, 0, 0, 0, 0);
  res->pid = (pid_t) r;
  res->pidfd = pidfd;
  return 0;
}
