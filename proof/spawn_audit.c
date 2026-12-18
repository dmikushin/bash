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
#include <errno.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>

#define DENY(nr) \
  BPF_JUMP (BPF_JMP | BPF_JEQ | BPF_K, (nr), 0, 1), \
  BPF_STMT (BPF_RET | BPF_K, SECCOMP_RET_ERRNO | (EPERM & SECCOMP_RET_DATA))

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
    DENY (__NR_clone),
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
  execvp (argv[1], argv + 1);
  perror ("spawn_audit: exec");
  return 2;
}
