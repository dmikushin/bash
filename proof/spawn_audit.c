/* spawn_audit.c - proof check (d) at stage 5: no fork for external commands.

   Installs a seccomp-BPF filter on itself that answers fork(2), vfork(2) and
   clone(2) with EPERM (clone3 is allowed: it is the spawn child's call, and
   the kernel's clone3 shares this number only with the spawn trampoline),
   then execs the program given.  The filter is inherited across execve and
   fork.  proof/spawn_audit.py runs the thin CLI under it on a script of
   external commands: any fork() taken for an external command fails the
   run.  A subshell is the negative control: it must fail. */

#ifndef _GNU_SOURCE
#  define _GNU_SOURCE
#endif
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <errno.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>

#define DENY(nr) \
  BPF_JUMP (BPF_JMP | BPF_JEQ | BPF_K, (nr), 0, 1), \
  BPF_STMT (BPF_RET | BPF_K, SECCOMP_RET_ERRNO | (EPERM & SECCOMP_RET_DATA))

/* clone(2) is the fork(3) call on x86-64 (glibc forks with clone(SIGCHLD);
   the spawn child is clone3 and, where clone3 answers ENOSYS - the Docker
   builder's seccomp profile - the raw clone(2) with CLONE_VM|CLONE_VFORK).
   So clone is denied only when CLONE_VM is not set. */
#define CLONE_VM_BIT 0x00000100

int
main (int argc, char **argv)
{
  struct sock_filter filter[] = {
    BPF_STMT (BPF_LD | BPF_W | BPF_ABS, offsetof (struct seccomp_data, arch)),
    BPF_JUMP (BPF_JMP | BPF_JEQ | BPF_K, AUDIT_ARCH_X86_64, 1, 0),
    BPF_STMT (BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
    BPF_STMT (BPF_LD | BPF_W | BPF_ABS, offsetof (struct seccomp_data, nr)),
    DENY (__NR_fork),
    DENY (__NR_vfork),
    BPF_JUMP (BPF_JMP | BPF_JEQ | BPF_K, __NR_clone, 0, 3),
    BPF_STMT (BPF_LD | BPF_W | BPF_ABS, offsetof (struct seccomp_data, args)),
    BPF_JUMP (BPF_JMP | BPF_JSET | BPF_K, CLONE_VM_BIT, 1, 0),
    BPF_STMT (BPF_RET | BPF_K, SECCOMP_RET_ERRNO | (EPERM & SECCOMP_RET_DATA)),
    BPF_STMT (BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
  };
  struct sock_fprog prog;

  if (argc < 2)
    {
      fprintf (stderr, "usage: %s program [args...]\n", argv[0]);
      return 2;
    }
  prog.len = (unsigned short) (sizeof filter / sizeof filter[0]);
  prog.filter = filter;
  if (prctl (PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) != 0 ||
      prctl (PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &prog) != 0)
    {
      perror ("spawn_audit: seccomp");
      return 2;
    }
  if (strcmp (argv[1], "--probe-fork") == 0)
    {
      /* filter-liveness control: fork must be refused (nonzero exit);
         if it somehow succeeded, exit 0 to fail the check */
      pid_t p = fork ();
      if (p == 0)
	_exit (0);
      if (p < 0)
	return 1;
      waitpid (p, NULL, 0);
      return 0;
    }
  execvp (argv[1], argv + 1);
  perror ("spawn_audit: exec");
  return 2;
}
