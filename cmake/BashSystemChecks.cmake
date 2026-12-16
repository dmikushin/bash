# The behaviour of system calls and library functions, the types and
# structures bash uses, and the rest of configure.ac after BASH_FUNC_STRCHRNUL.

# BASH_FUNC_DUP2_CLOEXEC_CHECK: does dup2 fail to clear close-on-exec?
bash_try(RUN bash_cv_dup2_broken [[
#include <sys/types.h>
#include <fcntl.h>
#include <stdlib.h>
#ifdef HAVE_UNISTD_H
# include <unistd.h>
#endif /* HAVE_UNISTD_H */
int
main()
{
  int fd1, fd2, fl;
  fd1 = open("/dev/null", 2);
  if (fcntl(fd1, 2, 1) < 0)
    exit(1);
  fd2 = dup2(fd1, 1);
  if (fd2 < 0)
    exit(2);
  fl = fcntl(fd2, 1, 0);
  /* fl will be 1 if dup2 did not reset the close-on-exec flag. */
  exit(fl != 1);
}
]])
if(bash_cv_dup2_broken)
  bash_define(DUP2_BROKEN)
endif()

# BASH_SYS_PGRP_SYNC: can a pgrp not be the pid of a zombie? (exit 0 = no)
bash_try_value(RUN bash_cv_pgrp_pipe no yes [[
#ifdef HAVE_UNISTD_H
#  include <unistd.h>
#endif
#ifdef HAVE_SYS_WAIT_H
#  include <sys/wait.h>
#endif
#include <stdlib.h>
int
main()
{
# ifdef GETPGRP_VOID
#  define getpgID()	getpgrp()
# else
#  define getpgID()	getpgrp(0)
#  define setpgid(x,y)	setpgrp(x,y)
# endif
	int pid1, pid2, fds[2];
	int status;
	char ok;

	switch (pid1 = fork()) {
	  case -1:
	    exit(1);
	  case 0:
	    setpgid(0, getpid());
	    exit(0);
	}
	setpgid(pid1, pid1);

	sleep(2);	/* let first child die */

	if (pipe(fds) < 0)
	  exit(2);

	switch (pid2 = fork()) {
	  case -1:
	    exit(3);
	  case 0:
	    setpgid(0, pid1);
	    ok = getpgID() == pid1;
	    write(fds[1], &ok, 1);
	    exit(0);
	}
	setpgid(pid2, pid1);

	close(fds[1]);
	if (read(fds[0], &ok, 1) != 1)
	  exit(4);
	wait(&status);
	wait(&status);
	exit(ok ? 0 : 5);
}
]])
if(bash_cv_pgrp_pipe STREQUAL "yes")
  bash_define(PGRP_PIPE)
endif()

# BASH_SYS_SIGNAL_VINTAGE: posix, 4.2bsd, svr3 or v7 signal functions.
if(NOT DEFINED CACHE{bash_cv_signal_vintage})
  bash_program(_text "\n#include <signal.h>\n" "
    sigset_t ss;
    struct sigaction sa;
    sigemptyset(&ss); sigsuspend(&ss);
    sigaction(SIGINT, &sa, (struct sigaction *) 0);
    sigprocmask(SIG_BLOCK, &ss, (sigset_t *) 0);
")
  bash_try(LINK bash_cv_posix_signals "${_text}")
  if(bash_cv_posix_signals)
    set(_vintage posix)
  else()
    bash_program(_text "\n#include <signal.h>\n" "
int mask = sigmask(SIGINT);
sigsetmask(mask); sigblock(mask); sigpause(mask);
")
    bash_try(LINK bash_cv_bsd_signals "${_text}")
    if(bash_cv_bsd_signals)
      set(_vintage 4.2bsd)
    else()
      bash_program(_text "\n#include <signal.h>\nvoid foo() { }\n" "
int mask = sigmask(SIGINT);
sigset(SIGINT, foo); sigrelse(SIGINT);
sighold(SIGINT); sigpause(SIGINT);
")
      bash_try(LINK bash_cv_sysv_signals "${_text}")
      if(bash_cv_sysv_signals)
        set(_vintage svr3)
      else()
        set(_vintage v7)
      endif()
    endif()
  endif()
  set(bash_cv_signal_vintage ${_vintage} CACHE INTERNAL "")
endif()
if(bash_cv_signal_vintage STREQUAL "posix")
  bash_define(HAVE_POSIX_SIGNALS)
elseif(bash_cv_signal_vintage STREQUAL "4.2bsd")
  bash_define(HAVE_BSD_SIGNALS)
elseif(bash_cv_signal_vintage STREQUAL "svr3")
  bash_define(HAVE_USG_SIGHOLD)
endif()

# BASH_SYS_ERRLIST
bash_program(_text "\n#include <errno.h>\n" "
extern char *sys_errlist[];
extern int sys_nerr;
char *msg = sys_errlist[sys_nerr - 1];
")
bash_try(LINK bash_cv_sys_errlist "${_text}")
if(bash_cv_sys_errlist)
  bash_define(HAVE_SYS_ERRLIST)
endif()

# BASH_SYS_SIGLIST and BASH_UNDER_SYS_SIGLIST
bash_check_decls(sys_siglist INCLUDES "#include <signal.h>
/* NetBSD declares sys_siglist in unistd.h.  */
#ifdef HAVE_UNISTD_H
# include <unistd.h>
#endif
")
bash_try(RUN bash_cv_sys_siglist [[
#include <sys/types.h>
#include <signal.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <stdlib.h>
#if !HAVE_DECL_SYS_SIGLIST
extern char *sys_siglist[];
#endif
int
main()
{
char *msg = sys_siglist[2];
exit(msg == 0);
}
]])
if(bash_cv_sys_siglist)
  bash_define(HAVE_SYS_SIGLIST)
endif()
bash_program(_text "
#include <sys/types.h>
#include <signal.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif" " char *msg = _sys_siglist[2]; ")
bash_try(COMPILE bash_cv_decl_under_sys_siglist "${_text}")
if(bash_cv_decl_under_sys_siglist)
  bash_define(UNDER_SYS_SIGLIST_DECLARED)
endif()
bash_try(RUN bash_cv_under_sys_siglist [[
#include <sys/types.h>
#include <signal.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <stdlib.h>
#ifndef UNDER_SYS_SIGLIST_DECLARED
extern char *_sys_siglist[];
#endif
int
main()
{
char *msg = (char *)_sys_siglist[2];
exit(msg == 0);
}
]])
if(bash_cv_under_sys_siglist)
  bash_define(HAVE_UNDER_SYS_SIGLIST)
endif()

# Various system types.
bash_check_type_egrep(clock_t "#include <sys/times.h>" long)
bash_check_type_egrep(sigset_t "#include <signal.h>" int)
if(HAVE_SYS_SOCKET_H)
  bash_check_type_egrep(socklen_t "#include <sys/socket.h>" "unsigned int" HAVE_SOCKLEN_T)
endif()
bash_type_exists(ac_cv_type_quad_t quad_t "${BASH_INCLUDES_DEFAULT}")
if(ac_cv_type_quad_t)
  bash_define(HAVE_QUAD_T 1)
endif()

# BASH_TYPE_RLIMIT
bash_program(_text "
#include <sys/types.h>
#include <sys/resource.h>" "rlim_t xxx;")
bash_try(COMPILE _bash_have_rlim_t "${_text}")
if(DEFINED CACHE{bash_cv_type_rlimit})
  # given on the command line
elseif(_bash_have_rlim_t)
  set(bash_cv_type_rlimit rlim_t CACHE INTERNAL "")
else()
  bash_try_run_status(bash_cv_sizeof_rlim_cur [[
#ifdef HAVE_SYS_TIME_H
#include <sys/time.h>
#endif
#include <stdlib.h>
#include <sys/resource.h>
int
main()
{
struct rlimit r;
exit(sizeof (r.rlim_cur));
}
]])
  bash_try_run_status(bash_cv_sizeof_quad_t [[
#include <sys/types.h>
#include <stdlib.h>
#if HAVE_INTTYPES_H
#include <inttypes.h>
#endif
#if HAVE_STDINT_H
#include <stdint.h>
#endif

int
main()
{
#if HAVE_QUAD_T
quad_t x;
exit(sizeof (x));
#else
exit (0);
#endif
}
]])
  if(bash_cv_sizeof_rlim_cur EQUAL SIZEOF_LONG)
    set(_rlimit "unsigned long")
  elseif(bash_cv_sizeof_rlim_cur EQUAL SIZEOF_LONG_LONG)
    set(_rlimit "unsigned long long")
  elseif(bash_cv_sizeof_rlim_cur EQUAL SIZEOF_INT)
    set(_rlimit "unsigned int")
  elseif(bash_cv_sizeof_rlim_cur EQUAL bash_cv_sizeof_quad_t)
    set(_rlimit quad_t)
  else()
    set(_rlimit "unsigned long")
  endif()
  set(bash_cv_type_rlimit "${_rlimit}" CACHE INTERNAL "")
endif()
bash_define(RLIMTYPE "${bash_cv_type_rlimit}")

# AC_TYPE_INTMAX_T / AC_TYPE_UINTMAX_T
bash_type_exists(ac_cv_type_intmax_t intmax_t "${BASH_INCLUDES_DEFAULT}")
if(ac_cv_type_intmax_t)
  bash_define(HAVE_INTMAX_T)
elseif(ac_cv_type_long_long_int)
  bash_define(intmax_t "long long int")
else()
  bash_define(intmax_t "long int")
endif()
bash_type_exists(ac_cv_type_uintmax_t uintmax_t "${BASH_INCLUDES_DEFAULT}")
if(ac_cv_type_uintmax_t)
  bash_define(HAVE_UINTMAX_T)
elseif(ac_cv_type_unsigned_long_long_int)
  bash_define(uintmax_t "unsigned long long int")
else()
  bash_define(uintmax_t "unsigned long int")
endif()
bash_check_sizeof(intmax_t SIZEOF_INTMAX_T)

# Presence and contents of structures used by system calls.
bash_check_member("struct termios" c_line DEFINE TERMIOS_LDISC INCLUDES "
#include <sys/types.h>
#include <termios.h>
")
bash_check_member("struct termio" c_line DEFINE TERMIO_LDISC INCLUDES "
#include <sys/types.h>
#include <termio.h>
")
set(_dirent_includes "
#include <stdio.h>
#include <sys/types.h>
#ifdef HAVE_UNISTD_H
# include <unistd.h>
#endif /* HAVE_UNISTD_H */
#if defined(HAVE_DIRENT_H)
# include <dirent.h>
#else
# define dirent direct
# ifdef HAVE_SYS_NDIR_H
#  include <sys/ndir.h>
# endif /* SYSNDIR */
# ifdef HAVE_SYS_DIR_H
#  include <sys/dir.h>
# endif /* SYSDIR */
# ifdef HAVE_NDIR_H
#  include <ndir.h>
# endif
#endif /* HAVE_DIRENT_H */
")
foreach(_member d_ino d_fileno d_namlen)
  bash_check_member("struct dirent" ${_member} INCLUDES "${_dirent_includes}")
endforeach()

# gl_CHECK_TYPE_STRUCT_DIRENT_D_TYPE
bash_program(_text "#include <sys/types.h>\n#include <dirent.h>" "struct dirent dp; dp.d_type = 0;")
bash_try(LINK gl_cv_struct_dirent_d_type "${_text}")
if(gl_cv_struct_dirent_d_type)
  bash_define(HAVE_STRUCT_DIRENT_D_TYPE)
endif()

# BASH_STRUCT_WINSIZE
bash_program(_text "
#include <sys/types.h>
#include <sys/ioctl.h>
" "
struct winsize x;
if (sizeof (x) > 0) return (0);
")
bash_try(COMPILE bash_cv_struct_winsize_ioctl "${_text}")
bash_program(_text "
#include <sys/types.h>
#include <sys/termios.h>
" "
struct winsize x;
if (sizeof (x) > 0) return (0);
")
bash_try(COMPILE bash_cv_struct_winsize_termios "${_text}")
if(NOT DEFINED CACHE{bash_cv_struct_winsize_header})
  if(bash_cv_struct_winsize_ioctl)
    set(bash_cv_struct_winsize_header ioctl_h CACHE INTERNAL "")
  elseif(bash_cv_struct_winsize_termios)
    set(bash_cv_struct_winsize_header termios_h CACHE INTERNAL "")
  else()
    set(bash_cv_struct_winsize_header other CACHE INTERNAL "")
  endif()
endif()
if(bash_cv_struct_winsize_header STREQUAL "ioctl_h")
  bash_define(STRUCT_WINSIZE_IN_SYS_IOCTL)
elseif(bash_cv_struct_winsize_header STREQUAL "termios_h")
  bash_define(STRUCT_WINSIZE_IN_TERMIOS)
endif()

# BASH_STRUCT_TIMEVAL
bash_program(_text "#if HAVE_SYS_TIME_H
		  #include <sys/time.h>
		  #endif
		  #include <time.h>
		" "static struct timeval x; x.tv_sec = x.tv_usec;")
bash_try(COMPILE bash_cv_struct_timeval "${_text}")
if(bash_cv_struct_timeval)
  bash_define(HAVE_TIMEVAL)
endif()

bash_check_member("struct stat" st_blocks)

# AC_STRUCT_TM
bash_program(_text "#include <sys/types.h>\n#include <time.h>\n" "struct tm tm;
				     int *p = &tm.tm_sec;
				     return !p;")
bash_try_value(COMPILE ac_cv_struct_tm time.h sys/time.h "${_text}")
if(ac_cv_struct_tm STREQUAL "sys/time.h")
  bash_define(TM_IN_SYS_TIME)
endif()

# AC_STRUCT_TIMEZONE
bash_check_member("struct tm" tm_zone INCLUDES "#include <sys/types.h>\n#include <${ac_cv_struct_tm}>\n")
if(ac_cv_member_struct_tm_tm_zone)
  bash_define(HAVE_TM_ZONE)
else()
  bash_check_decls(tzname INCLUDES "#include <time.h>\n")
  bash_program(_text "#include <time.h>
#if !HAVE_DECL_TZNAME
extern char *tzname[];
#endif" "return tzname[0][0];")
  bash_try(LINK ac_cv_var_tzname "${_text}")
  if(ac_cv_var_tzname)
    bash_define(HAVE_TZNAME)
  endif()
endif()

# BASH_STRUCT_TIMEZONE
if(NOT DEFINED CACHE{bash_cv_struct_timezone})
  bash_egrep_cpp(_bash_timezone_in_sys_time "struct timezone" "#include <sys/time.h>\n")
  if(_bash_timezone_in_sys_time)
    set(bash_cv_struct_timezone yes CACHE INTERNAL "")
  else()
    bash_egrep_cpp(bash_cv_struct_timezone "struct timezone" "#include <time.h>\n")
  endif()
endif()
if(bash_cv_struct_timezone)
  bash_define(HAVE_STRUCT_TIMEZONE)
endif()

# BASH_STRUCT_WEXITSTATUS_OFFSET
bash_try_run_status(bash_cv_wexitstatus_offset [[
#include <stdlib.h>
#include <unistd.h>

#include <sys/wait.h>

int
main(int c, char **v)
{
  pid_t pid, p;
  int s, i, n;

  s = 0;
  pid = fork();
  if (pid == 0)
    exit (42);

  /* wait for the process */
  p = wait(&s);
  if (p != pid)
    exit (255);

  /* crack s */
  for (i = 0; i < (sizeof(s) * 8); i++)
    {
      n = (s >> i) & 0xff;
      if (n == 42)
	exit (i);
    }

  exit (254);
}
]])
if(bash_cv_wexitstatus_offset GREATER 32)
  message(WARNING "bad exit status from test program -- defaulting to 0")
  bash_define(WEXITSTATUS_OFFSET 0)
else()
  bash_define(WEXITSTATUS_OFFSET ${bash_cv_wexitstatus_offset})
endif()

# BASH_CHECK_TYPE_STRUCT_TIMESPEC
foreach(_pair "time.h;TIME_H_DEFINES_STRUCT_TIMESPEC" "sys/time.h;SYS_TIME_H_DEFINES_STRUCT_TIMESPEC"
    "pthread.h;PTHREAD_H_DEFINES_STRUCT_TIMESPEC")
  list(GET _pair 0 _hdr)
  list(GET _pair 1 _name)
  string(MAKE_C_IDENTIFIER "${_hdr}" _id)
  bash_program(_text "#include <${_hdr}>" "static struct timespec x; x.tv_sec = x.tv_nsec;")
  bash_try(COMPILE bash_cv_sys_struct_timespec_in_${_id} "${_text}")
  if(bash_cv_sys_struct_timespec_in_${_id})
    bash_define(HAVE_STRUCT_TIMESPEC)
    bash_define(${_name})
    break()
  endif()
endforeach()

# BASH_STAT_TIME
set(_stat_includes "#include <sys/types.h>\n     #include <sys/stat.h>\n")
bash_check_member("struct stat" st_atim.tv_nsec INCLUDES "${_stat_includes}")
if(ac_cv_member_struct_stat_st_atim_tv_nsec)
  bash_program(_text "
            #include <sys/types.h>
            #include <sys/stat.h>
            #if HAVE_SYS_TIME_H
            # include <sys/time.h>
            #endif
            #include <time.h>
            struct timespec ts;
            struct stat st;
          " "
            st.st_atim = ts;
          ")
  bash_try(COMPILE ac_cv_typeof_struct_stat_st_atim_is_struct_timespec "${_text}")
  if(ac_cv_typeof_struct_stat_st_atim_is_struct_timespec)
    bash_define(TYPEOF_STRUCT_STAT_ST_ATIM_IS_STRUCT_TIMESPEC 1)
  endif()
else()
  bash_check_member("struct stat" st_atimespec.tv_nsec INCLUDES "${_stat_includes}")
  if(NOT ac_cv_member_struct_stat_st_atimespec_tv_nsec)
    bash_check_member("struct stat" st_atimensec INCLUDES "${_stat_includes}")
    if(NOT ac_cv_member_struct_stat_st_atimensec)
      bash_check_member("struct stat" st_atim.st__tim.tv_nsec INCLUDES "${_stat_includes}")
    endif()
  endif()
endif()

# BASH_FUNC_SBRK and BASH_FUNC_BRK: present and working.
foreach(_func sbrk brk)
  string(TOUPPER "${_func}" _id)
  if(_func STREQUAL "sbrk")
    set(_arg 4096)
  else()
    set(_arg 0)
  endif()
  bash_program(_text "#include <unistd.h>" " void *x = ${_func} (${_arg}); ")
  bash_try(LINK ac_cv_func_${_func} "${_text}")
  if(ac_cv_func_${_func})
    bash_try(RUN bash_cv_func_${_func} "
#include <stdlib.h>
#include <unistd.h>

int
main(int c, char **v)
{
	void *x;

	x = ${_func} (${_arg});
	exit ((x == (void *)-1) ? 1 : 0);
}
")
    if(bash_cv_func_${_func})
      bash_define(HAVE_${_id} 1)
    endif()
  endif()
endforeach()

# BASH_FUNC_STRSIGNAL
bash_program(_text "#include <sys/types.h>
#include <signal.h>
#include <string.h>" "char *s = (char *)strsignal(2);")
bash_try(LINK bash_cv_have_strsignal "${_text}")
if(bash_cv_have_strsignal)
  bash_define(HAVE_STRSIGNAL)
endif()

# BASH_FUNC_OPENDIR_CHECK
bash_try(RUN bash_cv_opendir_not_robust [[
#include <stdio.h>
#include <sys/types.h>
#include <fcntl.h>
#ifdef HAVE_UNISTD_H
# include <unistd.h>
#endif /* HAVE_UNISTD_H */
#ifdef HAVE_SYS_STAT_H
#include <sys/stat.h>
#endif
#if defined(HAVE_DIRENT_H)
# include <dirent.h>
#else
# define dirent direct
# ifdef HAVE_SYS_NDIR_H
#  include <sys/ndir.h>
# endif /* SYSNDIR */
# ifdef HAVE_SYS_DIR_H
#  include <sys/dir.h>
# endif /* SYSDIR */
# ifdef HAVE_NDIR_H
#  include <ndir.h>
# endif
#endif /* HAVE_DIRENT_H */
#include <stdlib.h>
int
main()
{
DIR *dir;
int fd, err;
err = mkdir("bash-aclocal", 0700);
if (err < 0) {
  perror("mkdir");
  exit(1);
}
unlink("bash-aclocal/not_a_directory");
fd = open("bash-aclocal/not_a_directory", O_WRONLY|O_CREAT|O_EXCL, 0666);
write(fd, "\n", 1);
close(fd);
dir = opendir("bash-aclocal/not_a_directory");
unlink("bash-aclocal/not_a_directory");
rmdir("bash-aclocal");
exit (dir == 0);
}
]])
if(bash_cv_opendir_not_robust)
  bash_define(OPENDIR_NOT_ROBUST)
endif()

# BASH_FUNC_ULIMIT_MAXFDS
bash_try(RUN bash_cv_ulimit_maxfds [[
#include <stdlib.h>
#ifdef HAVE_ULIMIT_H
#include <ulimit.h>
#endif
int
main()
{
long maxfds = ulimit(4, 0L);
exit (maxfds == -1L);
}
]])
if(bash_cv_ulimit_maxfds)
  bash_define(ULIMIT_MAXFDS)
endif()

# BASH_FUNC_FPURGE
bash_check_funcs(fpurge __fpurge)
bash_check_decls(fpurge INCLUDES "#include <stdio.h>\n")

# BASH_FUNC_GETENV
bash_try(RUN bash_cv_getenv_redef [[
#ifdef HAVE_UNISTD_H
#  include <unistd.h>
#endif
#include <stdlib.h>
char *
getenv (const char *name)
{
return "42";
}
int
main()
{
char *s;
/* The next allows this program to run, but does not allow bash to link
   when it redefines getenv.  I'm not really interested in figuring out
   why not. */
#if defined (NeXT)
exit(1);
#endif
s = getenv("ABCDE");
exit(s == 0);	/* force optimizer to leave getenv in */
}
]])
if(bash_cv_getenv_redef)
  bash_define(CAN_REDEFINE_GETENV)
endif()

# BASH_FUNC_GETCWD
if(ac_cv_func_getcwd)
  bash_try(RUN bash_cv_getcwd_malloc [[
#include <stdio.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <stdlib.h>

int
main()
{
	char	*xpwd;
	xpwd = getcwd(0, 0);
	exit (xpwd == 0);
}
]])
  if(NOT bash_cv_getcwd_malloc)
    bash_define(GETCWD_BROKEN)
    list(APPEND BASH_LIBOBJS getcwd)
  endif()
endif()
# Either way this is correct.
bash_define(HAVE_GETCWD)

# BASH_FUNC_POSIX_SETJMP
bash_try_value(RUN bash_cv_func_sigsetjmp present missing [[
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <sys/types.h>
#include <signal.h>
#include <setjmp.h>
#include <stdlib.h>

int
main()
{
#if !defined (_POSIX_VERSION) || !defined (HAVE_POSIX_SIGNALS)
exit (1);
#else

int code;
sigset_t set, oset, nset;
sigjmp_buf xx;

/* get the mask */
sigemptyset(&set);
sigemptyset(&oset);

sigprocmask(SIG_BLOCK, (sigset_t *)NULL, &oset);
/* paranoia -- make sure SIGINT is not blocked */
sigdelset (&oset, SIGINT);
sigprocmask (SIG_SETMASK, &oset, (sigset_t *)NULL);

/* save it */
code = sigsetjmp(xx, 1);
if (code)
{
  sigprocmask(SIG_BLOCK, (sigset_t *)NULL, &nset);
  /* could compare nset to oset here, but we just look for SIGINT */
  if (sigismember (&nset, SIGINT))
    exit(1);
  exit(0);
}

/* change it so that SIGINT is blocked */
sigaddset(&set, SIGINT);
sigprocmask(SIG_BLOCK, &set, (sigset_t *)NULL);

/* and siglongjmp */
siglongjmp(xx, 10);
exit(1);
#endif
}
]])
if(bash_cv_func_sigsetjmp STREQUAL "present")
  bash_define(HAVE_POSIX_SIGSETJMP)
endif()

# BASH_FUNC_STRCOLL
bash_try_value(RUN bash_cv_func_strcoll_broken yes no [[
#include <stdio.h>
#if defined (HAVE_LOCALE_H)
#include <locale.h>
#endif
#include <string.h>
#include <stdlib.h>

int
main(int c, char **v)
{
        int     r1, r2;
        char    *deflocale, *defcoll;

#ifdef HAVE_SETLOCALE
        deflocale = setlocale(LC_ALL, "");
	defcoll = setlocale(LC_COLLATE, "");
#endif

#ifdef HAVE_STRCOLL
	/* These two values are taken from tests/glob-test. */
        r1 = strcoll("abd", "aXd");
#else
	r1 = 0;
#endif
        r2 = strcmp("abd", "aXd");

	/* These two should both be greater than 0.  It is permissible for
	   a system to return different values, as long as the sign is the
	   same. */

        /* Exit with 1 (failure) if these two values are both > 0, since
	   this tests whether strcoll(3) is broken with respect to strcmp(3)
	   in the default locale. */
	exit (r1 > 0 && r2 > 0);
}
]])
if(bash_cv_func_strcoll_broken STREQUAL "yes")
  bash_define(STRCOLL_BROKEN)
endif()

# BASH_FUNC_SNPRINTF and BASH_FUNC_VSNPRINTF: present and standard-conformant.
if(ac_cv_func_snprintf)
  bash_try(RUN bash_cv_func_snprintf [[
#include <stdio.h>
#include <stdlib.h>

int
main()
{
  int n;
  n = snprintf (0, 0, "%s", "0123456");
  exit(n != 7);
}
]])
endif()
if(NOT ac_cv_func_snprintf OR NOT bash_cv_func_snprintf)
  bash_define(HAVE_SNPRINTF 0)
endif()
if(ac_cv_func_vsnprintf)
  bash_try(RUN bash_cv_func_vsnprintf [[
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static int
foo(const char *fmt, ...)
{
  va_list args;
  int n;

  va_start(args, fmt);
  n = vsnprintf(0, 0, fmt, args);
  va_end (args);
  return n;
}

int
main()
{
  int n;
  n = foo("%s", "0123456");
  exit(n != 7);
}
]])
endif()
if(NOT ac_cv_func_vsnprintf OR NOT bash_cv_func_vsnprintf)
  bash_define(HAVE_VSNPRINTF 0)
endif()

# BASH_FUNC_STRTOIMAX
bash_check_funcs(strtoimax)
bash_check_decls(strtoimax)
if(NOT ac_cv_func_strtoimax)
  list(APPEND BASH_LIBOBJS strtoimax)
endif()

# BASH_FUNC_UNLOCKED_IO
bash_check_decls(clearerr_unlocked feof_unlocked ferror_unlocked fflush_unlocked
  fgets_unlocked fputc_unlocked fputs_unlocked fread_unlocked fwrite_unlocked
  getc_unlocked getchar_unlocked putc_unlocked putchar_unlocked)

# BASH_FUNC_STD_PUTENV / BASH_FUNC_STD_UNSETENV: the standard prototypes, or
# no function at all (lib/sh/getenv.c declares them itself).
foreach(_pair "putenv;char *" "unsetenv;const char *")
  list(GET _pair 0 _func)
  list(GET _pair 1 _arg)
  string(TOUPPER "${_func}" _id)
  if(ac_cv_func_${_func})
    bash_program(_text "
#if HAVE_STDLIB_H
#include <stdlib.h>
#endif
#if HAVE_STDDEF_H
#include <stddef.h>
#endif
extern int ${_func} (${_arg});
" "return (${_func} == 0);")
    bash_try(LINK bash_cv_std_${_func} "${_text}")
    if(bash_cv_std_${_func})
      bash_define(HAVE_STD_${_id})
    endif()
  else()
    bash_define(HAVE_STD_${_id})
  endif()
endforeach()

# BASH_FUNC_PRINTF_A_FORMAT
bash_try(RUN bash_cv_printf_a_format [[
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int
main()
{
	double y = 0.0;
	char abuf[1024];

	sprintf(abuf, "%A", y);
	exit(strchr(abuf, 'P') == (char *)0);
}
]])
if(bash_cv_printf_a_format)
  bash_define(HAVE_PRINTF_A_FORMAT)
endif()

# BASH_FUNC_FNMATCH_EQUIV_FALLBACK
bash_try(RUN bash_cv_fnmatch_equiv_fallback [=[
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <fnmatch.h>
#include <locale.h>

char *pattern = "[[=a=]]";

/* char *string = "ä"; */
unsigned char string[4] = { '\xc3', '\xa4', '\0' };

int
main (int c, char **v)
{
  setlocale (LC_ALL, "en_US.UTF-8");
  if (fnmatch (pattern, (const char *)string, 0) != FNM_NOMATCH)
    exit (0);
  exit (1);
}
]=])
if(bash_cv_fnmatch_equiv_fallback)
  bash_define(FNMATCH_EQUIV_FALLBACK 1)
else()
  bash_define(FNMATCH_EQUIV_FALLBACK 0)
endif()

# BASH_SYS_REINSTALL_SIGHANDLERS (exit 0: handlers stay installed)
bash_try_value(RUN bash_cv_must_reinstall_sighandlers no yes [[
#include <signal.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <stdlib.h>

typedef void sigfunc(int);

volatile int nsigint;

#ifdef HAVE_POSIX_SIGNALS
sigfunc *
set_signal_handler(int sig, sigfunc *handler)
{
  struct sigaction act, oact;
  act.sa_handler = handler;
  act.sa_flags = 0;
  sigemptyset (&act.sa_mask);
  sigemptyset (&oact.sa_mask);
  sigaction (sig, &act, &oact);
  return (oact.sa_handler);
}
#else
#define set_signal_handler(s, h) signal(s, h)
#endif

void
sigint(int s)
{
  nsigint++;
}

int
main()
{
	nsigint = 0;
	set_signal_handler(SIGINT, sigint);
	kill((int)getpid(), SIGINT);
	kill((int)getpid(), SIGINT);
	exit(nsigint != 2);
}
]])
if(bash_cv_must_reinstall_sighandlers STREQUAL "yes")
  bash_define(MUST_REINSTALL_SIGHANDLERS)
endif()

# BASH_SYS_JOB_CONTROL_MISSING
bash_program(_text [[
#include <sys/types.h>
#ifdef HAVE_SYS_WAIT_H
#include <sys/wait.h>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <signal.h>

/* add more tests in here as appropriate */

/* signal type */
#if !defined (HAVE_POSIX_SIGNALS) && !defined (HAVE_BSD_SIGNALS)
#error
#endif

/* signals and tty control. */
#if !defined (SIGTSTP) || !defined (SIGSTOP) || !defined (SIGCONT)
#error
#endif

/* process control */
#if !defined (WNOHANG) || !defined (WUNTRACED) 
#error
#endif

/* Posix systems have tcgetpgrp and waitpid. */
#if defined (_POSIX_VERSION) && !defined (HAVE_TCGETPGRP)
#error
#endif

#if defined (_POSIX_VERSION) && !defined (HAVE_WAITPID)
#error
#endif

/* Other systems have TIOCSPGRP/TIOCGPRGP and wait3. */
#if !defined (_POSIX_VERSION) && !defined (HAVE_WAIT3)
#error
#endif
]] " int x; ")
bash_try_value(COMPILE bash_cv_job_control_missing present missing "${_text}")
if(bash_cv_job_control_missing STREQUAL "missing")
  bash_define(JOB_CONTROL_MISSING)
endif()

# BASH_SYS_NAMED_PIPES
bash_try_value(RUN bash_cv_sys_named_pipes present missing [[
#include <sys/types.h>
#include <sys/stat.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>

/* Add more tests in here as appropriate. */
int
main()
{
int fd, err;

#if defined (HAVE_MKFIFO)
exit (0);
#endif

#if !defined (S_IFIFO) && (defined (_POSIX_VERSION) && !defined (S_ISFIFO))
exit (1);
#endif

#if defined (NeXT)
exit (1);
#endif
err = mkdir("bash-aclocal", 0700);
if (err < 0) {
  perror ("mkdir");
  exit(1);
}
fd = mknod ("bash-aclocal/sh-np-autoconf", 0666 | S_IFIFO, 0);
if (fd == -1) {
  rmdir ("bash-aclocal");
  exit (1);
}
close(fd);
unlink ("bash-aclocal/sh-np-autoconf");
rmdir ("bash-aclocal");
exit(0);
}
]])
if(bash_cv_sys_named_pipes STREQUAL "missing")
  bash_define(NAMED_PIPES_MISSING)
endif()

# AC_HEADER_TIOCGWINSZ
bash_try(COMPILE ac_cv_sys_tiocgwinsz_in_termios_h "${BASH_INCLUDES_DEFAULT}
#include <termios.h>
const int tiocgwinsz = TIOCGWINSZ;
")
if(NOT ac_cv_sys_tiocgwinsz_in_termios_h)
  bash_try(COMPILE ac_cv_sys_tiocgwinsz_in_sys_ioctl_h "${BASH_INCLUDES_DEFAULT}
#include <sys/ioctl.h>
const int tiocgwinsz = TIOCGWINSZ;
")
  if(ac_cv_sys_tiocgwinsz_in_sys_ioctl_h)
    bash_define(GWINSZ_IN_SYS_IOCTL)
  endif()
endif()

# BASH_HAVE_TIOCSTAT and BASH_HAVE_FIONREAD
foreach(_pair "TIOCSTAT;TIOCSTAT_IN_SYS_IOCTL" "FIONREAD;FIONREAD_IN_SYS_IOCTL")
  list(GET _pair 0 _macro)
  list(GET _pair 1 _name)
  string(TOLOWER "${_macro}" _id)
  bash_program(_text "
#include <sys/types.h>
#include <sys/ioctl.h>" "int x = ${_macro};")
  bash_try(COMPILE bash_cv_${_id}_in_ioctl "${_text}")
  if(bash_cv_${_id}_in_ioctl)
    bash_define(${_name})
  endif()
endforeach()

# BASH_CHECK_WCONTINUED (exit 0: available and working)
bash_try_value(RUN bash_cv_wcontinued_broken no yes [[
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>

#ifndef errno
extern int errno;
#endif
int
main()
{
	int	x;

	x = waitpid(-1, (int *)0, WNOHANG|WCONTINUED);
	if (x == -1 && errno == EINVAL)
		exit (1);
	else
		exit (0);
}
]])
if(bash_cv_wcontinued_broken STREQUAL "yes")
  bash_define(WCONTINUED_BROKEN)
endif()

# BASH_CHECK_SPEED_T
bash_program(_text "#include <sys/types.h>" "speed_t x;")
bash_try(COMPILE bash_cv_speed_t_in_sys_types "${_text}")
if(bash_cv_speed_t_in_sys_types)
  bash_define(SPEED_T_IN_SYS_TYPES)
endif()

# BASH_CHECK_GETPW_FUNCS
bash_egrep_cpp(bash_cv_getpw_declared "getpwuid" "
#include <sys/types.h>
#ifdef HAVE_UNISTD_H
#  include <unistd.h>
#endif
#include <pwd.h>
")
if(bash_cv_getpw_declared)
  bash_define(HAVE_GETPW_DECLS)
endif()

# BASH_CHECK_RTSIGS
bash_try(RUN bash_cv_unusable_rtsigs [[
#include <sys/types.h>
#include <signal.h>
#include <stdlib.h>

#ifndef NSIG
#  define NSIG 64
#endif

int
main ()
{
  int n_sigs = 2 * NSIG;
#ifdef SIGRTMIN
  int rtmin = SIGRTMIN;
#else
  int rtmin = 0;
#endif

  exit(rtmin < n_sigs);
}
]])
if(bash_cv_unusable_rtsigs)
  bash_define(UNUSABLE_RT_SIGNALS)
endif()

# BASH_CHECK_SYS_SIGLIST: compile in siglist.c when the system has no table.
if(NOT bash_cv_sys_siglist AND NOT bash_cv_under_sys_siglist AND NOT bash_cv_have_strsignal)
  set(BASH_SIGLIST_O ON)
else()
  set(BASH_SIGLIST_O OFF)
endif()

# BASH_CHECK_KERNEL_RLIMIT
if(host_os MATCHES "^hpux")
  bash_program(_text "
#include <sys/types.h>
#include <sys/resource.h>
" "
  int f;
  f = RLIMIT_DATA;
")
  bash_try(COMPILE bash_cv_rlimit "${_text}")
  if(NOT bash_cv_rlimit)
    bash_program(_text "
#include <sys/types.h>
#define _KERNEL
#include <sys/resource.h>
#undef _KERNEL
" "
  int f;
  f = RLIMIT_DATA;
")
    bash_try(COMPILE bash_cv_kernel_rlimit "${_text}")
    if(bash_cv_kernel_rlimit)
      bash_define(RLIMIT_NEEDS_KERNEL)
    endif()
  endif()
endif()

# BASH_CHECK_LIB_TERMCAP: which library has the termcap functions; the
# bundled lib/termcap when none does.
if(BASH_READLINE)
  set(_prefer_curses ${BASH_CURSES})
  if(host_os MATCHES "^aix")
    set(_prefer_curses ON)
  endif()
  if(NOT DEFINED CACHE{bash_cv_termcap_lib})
    bash_func_links(tgetent)
    if(ac_cv_func_tgetent)
      set(_termcap libc)
    else()
      set(_termcap gnutermcap)
      foreach(_lib termcap tinfo curses ncursesw ncurses)
        bash_check_lib(${_lib} tgetent)
        if(ac_cv_lib_${_lib}_tgetent)
          set(_termcap lib${_lib})
          break()
        endif()
      endforeach()
    endif()
    set(bash_cv_termcap_lib ${_termcap} CACHE INTERNAL "")
  endif()
  if(bash_cv_termcap_lib STREQUAL "gnutermcap" AND NOT _prefer_curses)
    set(TERMCAP_LIB bash-termcap)   # the target lib/termcap builds
    set(BASH_BUILD_TERMCAP ON)
  elseif(bash_cv_termcap_lib STREQUAL "libtermcap" AND NOT _prefer_curses)
    set(TERMCAP_LIB termcap)
  elseif(bash_cv_termcap_lib STREQUAL "libc")
    set(TERMCAP_LIB "")
  elseif(bash_cv_termcap_lib MATCHES "^lib(tinfo|ncursesw|ncurses|curses)$")
    set(TERMCAP_LIB ${CMAKE_MATCH_1})
  else()
    # we assume ncurses is installed somewhere the linker can find it
    set(TERMCAP_LIB ncurses)
  endif()
endif()

# RL_LIB_READLINE_VERSION: an installed readline is used only from version 8
# on; it is found in the standard places and in CMAKE_PREFIX_PATH.
if(BASH_READLINE AND BASH_INSTALLED_READLINE)
  find_path(BASH_READLINE_INCLUDE_DIR readline/readline.h)
  find_library(BASH_READLINE_LIBRARY readline)
  if(BASH_HISTORY OR BASH_BANG_HISTORY)
    find_library(BASH_HISTORY_LIBRARY history)
  endif()
  if(NOT DEFINED CACHE{ac_cv_rl_version})
    set(_version 0.0)
    if(BASH_READLINE_INCLUDE_DIR AND BASH_READLINE_LIBRARY)
      _bash_run_directory(_dir)
      file(REMOVE "${_dir}/conftest.rlv")
      _bash_source(_text [[
#include <stdio.h>
#include <readline/readline.h>
#include <stdlib.h>

extern int rl_gnu_readline_p;

int
main()
{
	FILE *fp;
	fp = fopen("conftest.rlv", "w");
	if (fp == 0)
		exit(1);
	if (rl_gnu_readline_p != 1)
		fprintf(fp, "0.0\n");
	else
		fprintf(fp, "%s\n", rl_library_version ? rl_library_version : "0.0");
	fclose(fp);
	exit(0);
}
]])
      try_run(_status _ok SOURCE_FROM_CONTENT conftest.c "${_text}" NO_CACHE
        CMAKE_FLAGS "-DINCLUDE_DIRECTORIES=${BASH_READLINE_INCLUDE_DIR}"
        LINK_OPTIONS ${BASH_CHECK_LINK_OPTIONS}
        LINK_LIBRARIES ${BASH_READLINE_LIBRARY} ${TERMCAP_LIB} ${BASH_CHECK_LIBS}
        WORKING_DIRECTORY "${_dir}")
      if(_ok AND _status EQUAL 0 AND EXISTS "${_dir}/conftest.rlv")
        file(STRINGS "${_dir}/conftest.rlv" _version LIMIT_COUNT 1)
      endif()
    endif()
    set(ac_cv_rl_version "${_version}" CACHE INTERNAL "")
  endif()
  message(STATUS "version of installed readline library: ${ac_cv_rl_version}")
  if(NOT ac_cv_rl_version MATCHES "^(8|9)")
    message(WARNING "installed readline library is too old to be linked with bash; using private bash version")
    set(BASH_INSTALLED_READLINE OFF)
  elseif((BASH_HISTORY OR BASH_BANG_HISTORY) AND NOT BASH_HISTORY_LIBRARY)
    message(FATAL_ERROR "BASH_INSTALLED_READLINE: readline ${ac_cv_rl_version} found, but no history library")
  endif()
endif()

# BASH_CHECK_DEV_FD
if(NOT DEFINED CACHE{bash_cv_dev_fd})
  execute_process(COMMAND sh -c [[
if test -d /dev/fd && (exec test -r /dev/fd/0 < /dev/null) ; then
   if (exec test -r /dev/fd/3 3</dev/null) ; then
     echo standard
   else
     echo absent
   fi
elif test "$1" = "openedition" && (exec test -r /dev/fd0 < /dev/null); then
  echo nodir
elif test -d /proc/self/fd && (exec test -r /proc/self/fd/0 < /dev/null) ; then
  echo whacky
else
  echo absent
fi]] sh "${host_os}" OUTPUT_VARIABLE _dev_fd OUTPUT_STRIP_TRAILING_WHITESPACE)
  set(bash_cv_dev_fd "${_dev_fd}" CACHE INTERNAL "")
endif()
if(bash_cv_dev_fd STREQUAL "standard")
  bash_define(HAVE_DEV_FD)
  bash_define(DEV_FD_PREFIX "\"/dev/fd/\"")
elseif(bash_cv_dev_fd STREQUAL "whacky")
  bash_define(HAVE_DEV_FD)
  bash_define(DEV_FD_PREFIX "\"/proc/self/fd/\"")
elseif(bash_cv_dev_fd STREQUAL "nodir")
  bash_define(HAVE_DEV_FD)
  bash_define(DEV_FD_PREFIX "\"/dev/fd\"")
endif()

# BASH_CHECK_DEV_STDIN
if(NOT DEFINED CACHE{bash_cv_dev_stdin})
  execute_process(COMMAND sh -c "(exec test -r /dev/stdin < /dev/null)" RESULT_VARIABLE _rc)
  if(_rc EQUAL 0)
    set(bash_cv_dev_stdin present CACHE INTERNAL "")
  else()
    set(bash_cv_dev_stdin absent CACHE INTERNAL "")
  endif()
endif()
if(bash_cv_dev_stdin STREQUAL "present")
  bash_define(HAVE_DEV_STDIN)
endif()

# BASH_SYS_DEFAULT_MAIL_DIR
if(NOT DEFINED CACHE{bash_cv_mail_dir})
  set(bash_cv_mail_dir unknown CACHE INTERNAL "")
  foreach(_dir /var/mail /var/spool/mail /usr/mail /usr/spool/mail)
    if(IS_DIRECTORY "${_dir}")
      set(bash_cv_mail_dir "${_dir}" CACHE INTERNAL "")
      break()
    endif()
  endforeach()
endif()
bash_define(DEFAULT_MAIL_DIRECTORY "\"${bash_cv_mail_dir}\"")

if(bash_cv_job_control_missing STREQUAL "present" AND BASH_JOB_CONTROL)
  bash_define(JOB_CONTROL)
  set(BASH_JOBS_SOURCE jobs.c)
else()
  set(BASH_JOBS_SOURCE nojobs.c)
endif()

# The section of host-specific definitions and flags.
set(LOCAL_CFLAGS "")
set(LOCAL_LDFLAGS "")
set(LOCAL_LIBS "")
if(host_os MATCHES "^sysv4\\.2")
  bash_define(SVR4_2)
  bash_define(SVR4)
elseif(host_os MATCHES "^sysv4")
  bash_define(SVR4)
elseif(host_os MATCHES "^sysv5")
  bash_define(SVR5)
elseif(host_os MATCHES "^hpux9")
  set(LOCAL_CFLAGS -DHPUX9 -DHPUX -DTGETENT_BROKEN -DTGETFLAG_BROKEN)
elseif(host_os MATCHES "^hpux")
  set(LOCAL_CFLAGS -DHPUX -DTGETENT_BROKEN -DTGETFLAG_BROKEN)
elseif(host_os MATCHES "^dgux")
  set(LOCAL_CFLAGS -D_DGUX_SOURCE)
  set(LOCAL_LIBS dgc)
elseif(host_os MATCHES "^isc")
  set(LOCAL_CFLAGS -Disc386)
elseif(host_os MATCHES "^rhapsody")
  set(LOCAL_CFLAGS -DRHAPSODY)
elseif(host_os MATCHES "^darwin")
  set(LOCAL_CFLAGS -DMACOSX -DPIPESIZE_DYNAMIC)
elseif(host_os MATCHES "^sco3\\.2v5")
  set(LOCAL_CFLAGS -b elf -DWAITPID_BROKEN -DPATH_MAX=1024)
elseif(host_os MATCHES "^sco3\\.2v4")
  set(LOCAL_CFLAGS -DMUST_UNBLOCK_CHLD -DPATH_MAX=1024)
elseif(host_os MATCHES "^sco3\\.2")
  set(LOCAL_CFLAGS -DMUST_UNBLOCK_CHLD)
elseif(host_os MATCHES "^sunos4")
  set(LOCAL_CFLAGS -DSunOS4)
elseif(host_os MATCHES "^solaris2\\.5")
  set(LOCAL_CFLAGS -DSunOS5 -DSOLARIS)
elseif(host_os MATCHES "^solaris2")
  set(LOCAL_CFLAGS -DSOLARIS)
elseif(host_os MATCHES "^lynxos")
  set(LOCAL_CFLAGS -DRECYCLES_PIDS)
elseif(host_os MATCHES "^linux")
  set(LOCAL_LDFLAGS -rdynamic)   # allow dynamic loading
  if(NOT CMAKE_SYSTEM_VERSION MATCHES "^(1\\.|2\\.[0123])")
    bash_define(PGRP_PIPE)
  endif()
elseif(host_os MATCHES "^(netbsd|openbsd)")
  set(LOCAL_CFLAGS -DDEV_FD_STAT_BROKEN)
elseif(host_os MATCHES "^(freebsd|midnightbsd)")
  set(LOCAL_CFLAGS -DHEREDOC_PIPESIZE=4096)
elseif(host_os MATCHES "qnx[67]")
  set(LOCAL_LIBS ncurses)
elseif(host_os MATCHES "qnx")
  set(LOCAL_CFLAGS -Dqnx -F -3s)
  set(LOCAL_LDFLAGS -3s)
  set(LOCAL_LIBS unix ncurses)
elseif(host_os MATCHES "^powerux")
  set(LOCAL_LIBS gen)
elseif(host_os MATCHES "^(cygwin|msys)")
  set(LOCAL_CFLAGS -DRECYCLES_PIDS)
elseif(host_os MATCHES "^(opennt|interix)")
  set(LOCAL_CFLAGS -DNO_MAIN_ENV_ARG -DBROKEN_DIRENT_D_INO -D_POSIX_SOURCE -D_ALL_SOURCE -DRECYCLES_PIDS)
elseif(host_os MATCHES "openstep")
  set(LOCAL_CFLAGS -D__APPLE_CC__)
endif()
# configure matched the compiler's name: "${host_os}-${CC}" against *gcc*.
if(CMAKE_C_COMPILER MATCHES "gcc")
  if(host_os MATCHES "^aix4\\.2")
    set(LOCAL_LDFLAGS -Xlinker -bexpall -Xlinker -brtl)
  elseif(host_os MATCHES "^bsdi[45]")
    set(LOCAL_LDFLAGS -rdynamic)
  elseif(host_os MATCHES "^hpux11")
    set(LOCAL_LDFLAGS -Wl,-E)
  endif()
elseif(host_os MATCHES "^aix4\\.2")
  set(LOCAL_LDFLAGS -bexpall -brtl)
endif()
if(host_os MATCHES "^(freebsd|openbsd|netbsd|dragonfly|midnightbsd)")
  set(LOCAL_LDFLAGS -rdynamic)   # allow dynamic loading
endif()
if(host_cpu MATCHES "cray")
  set(LOCAL_CFLAGS -DCRAY)
endif()
if("${host_cpu}-${host_os}" MATCHES "^ibmrt-.*bsd4")
  set(LOCAL_CFLAGS -ma -U__STDC__)
endif()
if(host MATCHES "^m88k-motorola-sysv3$")
  set(LOCAL_CFLAGS -DWAITPID_BROKEN)
elseif(host MATCHES "^mips-pyramid-sysv4$")
  set(LOCAL_CFLAGS -Xa)
endif()
