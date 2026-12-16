/* config.h -- Configuration file for bash. */

/* Copyright (C) 1987-2009,2011-2012,2013-2024 Free Software Foundation, Inc.

   This file is part of GNU Bash, the Bourne Again SHell.

   Bash is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   Bash is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with Bash.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef _CONFIG_H_
#define _CONFIG_H_

/* Template settings for autoconf */

/* Configuration feature settings controllable by autoconf. */

/* Define JOB_CONTROL if your operating system supports
   BSD-like job control. */
#cmakedefine JOB_CONTROL @JOB_CONTROL@

/* Define ALIAS if you want the alias features. */
#cmakedefine ALIAS @ALIAS@

/* Define PUSHD_AND_POPD if you want those commands to be compiled in.
   (Also the `dirs' commands.) */
#cmakedefine PUSHD_AND_POPD @PUSHD_AND_POPD@

/* Define BRACE_EXPANSION if you want curly brace expansion a la Csh:
   foo{a,b} -> fooa foob.  Even if this is compiled in (the default) you
   can turn it off at shell startup with `-nobraceexpansion', or during
   shell execution with `set +o braceexpand'. */
#cmakedefine BRACE_EXPANSION @BRACE_EXPANSION@

/* Define READLINE to get the nifty/glitzy editing features.
   This is on by default.  You can turn it off interactively
   with the -nolineediting flag. */
#cmakedefine READLINE @READLINE@

/* Define BANG_HISTORY if you want to have Csh style "!" history expansion.
   This is unrelated to READLINE. */
#cmakedefine BANG_HISTORY @BANG_HISTORY@

/* Define HISTORY if you want to have access to previously typed commands.

   If both HISTORY and READLINE are defined, you can get at the commands
   with line editing commands, and you can directly manipulate the history
   from the command line.

   If only HISTORY is defined, the `fc' and `history' builtins are
   available. */
#cmakedefine HISTORY @HISTORY@

/* Define this if you want completion that puts all alternatives into
   a brace expansion shell expression. */
#if defined (BRACE_EXPANSION) && defined (READLINE)
#  define BRACE_COMPLETION
#endif /* BRACE_EXPANSION */

/* Define DEFAULT_ECHO_TO_XPG if you want the echo builtin to interpret
   the backslash-escape characters by default, like the XPG Single Unix
   Specification V2 for echo.
   This requires that V9_ECHO be defined. */
#cmakedefine DEFAULT_ECHO_TO_XPG @DEFAULT_ECHO_TO_XPG@

/* Define HELP_BUILTIN if you want the `help' shell builtin and the long
   documentation strings compiled into the shell. */
#cmakedefine HELP_BUILTIN @HELP_BUILTIN@

/* Define RESTRICTED_SHELL if you want the generated shell to have the
   ability to be a restricted one.  The shell thus generated can become
   restricted by being run with the name "rbash", or by setting the -r
   flag. */
#cmakedefine RESTRICTED_SHELL @RESTRICTED_SHELL@

/* Define DISABLED_BUILTINS if you want "builtin foo" to always run the
   shell builtin "foo", even if it has been disabled with "enable -n foo". */
#cmakedefine DISABLED_BUILTINS @DISABLED_BUILTINS@

/* Define PROCESS_SUBSTITUTION if you want the K*rn shell-like process
   substitution features "<(file)". */
/* Right now, you cannot do this on machines without fully operational
   FIFO support.  This currently include NeXT and Alliant. */
#cmakedefine PROCESS_SUBSTITUTION @PROCESS_SUBSTITUTION@

/* Define PROMPT_STRING_DECODE if you want the backslash-escaped special
   characters in PS1 and PS2 expanded.  Variable expansion will still be
   performed. */
#cmakedefine PROMPT_STRING_DECODE @PROMPT_STRING_DECODE@

/* Define SELECT_COMMAND if you want the Korn-shell style `select' command:
	select word in word_list; do command_list; done */
#cmakedefine SELECT_COMMAND @SELECT_COMMAND@

/* Define COMMAND_TIMING of you want the ksh-style `time' reserved word and
   the ability to time pipelines, functions, and builtins. */
#cmakedefine COMMAND_TIMING @COMMAND_TIMING@

/* Define ARRAY_VARS if you want ksh-style one-dimensional array variables. */
#cmakedefine ARRAY_VARS @ARRAY_VARS@

/* Define DPAREN_ARITHMETIC if you want the ksh-style ((...)) arithmetic
   evaluation command. */
#cmakedefine DPAREN_ARITHMETIC @DPAREN_ARITHMETIC@

/* Define EXTENDED_GLOB if you want the ksh-style [*+@?!](patlist) extended
   pattern matching. */
#cmakedefine EXTENDED_GLOB @EXTENDED_GLOB@

/* Define EXTGLOB_DEFAULT to the value you'd like the extglob shell option
   to have by default */
#define EXTGLOB_DEFAULT @EXTGLOB_DEFAULT@

/* Define COND_COMMAND if you want the ksh-style [[...]] conditional
   command. */
#cmakedefine COND_COMMAND @COND_COMMAND@

/* Define COND_REGEXP if you want extended regular expression matching and the
   =~ binary operator in the [[...]] conditional command. */
@BASH_CONFIG_LINE_COND_REGEXP@

/* Define COPROCESS_SUPPORT if you want support for ksh-like coprocesses and
   the `coproc' reserved word */
@BASH_CONFIG_LINE_COPROCESS_SUPPORT@

/* Define ARITH_FOR_COMMAND if you want the ksh93-style
	for (( init; test; step )) do list; done
   arithmetic for command. */
#cmakedefine ARITH_FOR_COMMAND @ARITH_FOR_COMMAND@

/* Define NETWORK_REDIRECTIONS if you want /dev/(tcp|udp)/host/port to open
   socket connections when used in redirections */
#cmakedefine NETWORK_REDIRECTIONS @NETWORK_REDIRECTIONS@

/* Define PROGRAMMABLE_COMPLETION for the programmable completion features
   and the complete builtin. */
#cmakedefine PROGRAMMABLE_COMPLETION @PROGRAMMABLE_COMPLETION@

/* Define NO_MULTIBYTE_SUPPORT to not compile in support for multibyte
   characters, even if the OS supports them. */
#cmakedefine NO_MULTIBYTE_SUPPORT @NO_MULTIBYTE_SUPPORT@

/* Define DEBUGGER if you want to compile in some features used only by the 
   bash debugger. */
#cmakedefine DEBUGGER @DEBUGGER@

/* Define STRICT_POSIX if you want bash to be strictly posix.2 conformant by
   default (except for echo; that is controlled separately). */
#cmakedefine STRICT_POSIX @STRICT_POSIX@

/* Define MEMSCRAMBLE if you want the bash malloc and free to scramble
   memory contents on malloc() and free(). */
#cmakedefine MEMSCRAMBLE @MEMSCRAMBLE@

/* Define for case-modifying variable attributes; variables modified on
   assignment */
#cmakedefine CASEMOD_ATTRS @CASEMOD_ATTRS@

/* Define for case-modifying word expansions */
#cmakedefine CASEMOD_EXPANSIONS @CASEMOD_EXPANSIONS@

/* Define to make the `direxpand' shopt option enabled by default. */
#cmakedefine DIRCOMPLETE_EXPAND_DEFAULT @DIRCOMPLETE_EXPAND_DEFAULT@

/* Define to make the `globasciiranges' shopt option enabled by default. */
#define GLOBASCII_DEFAULT @GLOBASCII_DEFAULT@

/* Define to allow functions to be imported from the environment. */
#cmakedefine FUNCTION_IMPORT @FUNCTION_IMPORT@

/* Define to make the `bash_source_fullpath' option enabled by default. */
#define BASH_SOURCE_FULLPATH_DEFAULT @BASH_SOURCE_FULLPATH_DEFAULT@

/* Define AFS if you are using Transarc's AFS. */
#cmakedefine AFS @AFS@

#cmakedefine ENABLE_NLS @ENABLE_NLS@

/* End of configuration settings controllable by autoconf. */
/* Other settable options appear in config-top.h. */

#include "config-top.h"

/* Beginning of autoconf additions. */

/* Characteristics of the C compiler */
#cmakedefine const @const@

#cmakedefine inline @inline@

#cmakedefine restrict @restrict@

#cmakedefine volatile @volatile@

/* Define if cpp supports the ANSI-C stringizing `#' operator */
#cmakedefine HAVE_STRINGIZE @HAVE_STRINGIZE@

/* Define if the compiler supports `long double' variables. */
#cmakedefine HAVE_LONG_DOUBLE @HAVE_LONG_DOUBLE@

#cmakedefine PROTOTYPES @PROTOTYPES@
#cmakedefine __PROTOTYPES @__PROTOTYPES@

#cmakedefine __CHAR_UNSIGNED__ @__CHAR_UNSIGNED__@

/* Define if the compiler supports `long long int' variables. */
#cmakedefine HAVE_LONG_LONG_INT @HAVE_LONG_LONG_INT@

#cmakedefine HAVE_UNSIGNED_LONG_LONG_INT @HAVE_UNSIGNED_LONG_LONG_INT@

/* The number of bytes in a int.  */
@BASH_CONFIG_LINE_SIZEOF_INT@

/* The number of bytes in a long.  */
@BASH_CONFIG_LINE_SIZEOF_LONG@

/* The number of bytes in a pointer to char.  */
@BASH_CONFIG_LINE_SIZEOF_CHAR_P@

/* The number of bytes in a size_t.  */
@BASH_CONFIG_LINE_SIZEOF_SIZE_T@

/* The number of bytes in a double (hopefully 8). */
@BASH_CONFIG_LINE_SIZEOF_DOUBLE@

/* The number of bytes in an `intmax_t'. */
@BASH_CONFIG_LINE_SIZEOF_INTMAX_T@

/* The number of bytes in a `long long', if we have one. */
@BASH_CONFIG_LINE_SIZEOF_LONG_LONG@

/* The number of bytes in a `wchar_t', if supported */
@BASH_CONFIG_LINE_SIZEOF_WCHAR_T@

#cmakedefine HAVE_C_BOOL @HAVE_C_BOOL@

/* System paths */

@BASH_CONFIG_LINE_DEFAULT_MAIL_DIRECTORY@

/* Characteristics of the system's header files and libraries that affect
   the compilation environment. */

/* These are set by AC_USE_SYSTEM_EXTENSIONS */

/* Define if the system does not provide POSIX.1 features except
   with this defined.  */
#cmakedefine _POSIX_1_SOURCE @_POSIX_1_SOURCE@

/* Define if you need to in order for stat and other things to work.  */
#cmakedefine _POSIX_SOURCE @_POSIX_SOURCE@

/* Define to use GNU libc extensions. */
#cmakedefine _GNU_SOURCE @_GNU_SOURCE@

/* Define to enable general system extensions on Solaris. */
#cmakedefine __EXTENSIONS__ @__EXTENSIONS__@

/* General system extensions on AIX */
#cmakedefine _ALL_SOURCE @_ALL_SOURCE@

#cmakedefine _POSIX_PTHREAD_SEMANTICS @_POSIX_PTHREAD_SEMANTICS@
#cmakedefine _TANDEM_SOURCE @_TANDEM_SOURCE@
#cmakedefine _MINIX @_MINIX@

/* Memory management functions. */

/* Define if using the bash version of malloc in lib/malloc/malloc.c */
#cmakedefine USING_BASH_MALLOC @USING_BASH_MALLOC@

#cmakedefine DISABLE_MALLOC_WRAPPERS @DISABLE_MALLOC_WRAPPERS@

/* Define if using alloca.c.  */
#cmakedefine C_ALLOCA @C_ALLOCA@

/* Define to one of _getb67, GETB67, getb67 for Cray-2 and Cray-YMP systems.
   This function is required for alloca.c support on those systems.  */
#cmakedefine CRAY_STACKSEG_END @CRAY_STACKSEG_END@

/* Define if you have alloca, as a function or macro.  */
#cmakedefine HAVE_ALLOCA @HAVE_ALLOCA@

/* Define if you have <alloca.h> and it should be used (not on Ultrix).  */
#cmakedefine HAVE_ALLOCA_H @HAVE_ALLOCA_H@

/* Define if major/minor/makedev is defined in <sys/mkdev.h> */
#cmakedefine MAJOR_IN_MAKEDEV @MAJOR_IN_MAKEDEV@

/* Define if major/minor/makedev is defined in <sys/sysmacros.h> */
#cmakedefine MAJOR_IN_SYSMACROS @MAJOR_IN_SYSMACROS@

/* SYSTEM TYPES */

/* Define to `long' if <sys/types.h> doesn't define.  */
#cmakedefine off_t @off_t@

/* Define to `int' if <sys/types.h> doesn't define. */
#cmakedefine mode_t @mode_t@

/* Define to `int' if <signal.h> doesn't define. */
#cmakedefine sigset_t @sigset_t@

/* Define to `int' if <sys/types.h> doesn't define.  */
#cmakedefine pid_t @pid_t@

/* Define to `short' if <sys/types.h> doesn't define.  */
#cmakedefine bits16_t @bits16_t@

/* Define to `unsigned short' if <sys/types.h> doesn't define.  */
#cmakedefine u_bits16_t @u_bits16_t@

/* Define to `int' if <sys/types.h> doesn't define.  */
#cmakedefine bits32_t @bits32_t@

/* Define to `unsigned int' if <sys/types.h> doesn't define.  */
#cmakedefine u_bits32_t @u_bits32_t@

/* Define to `double' if <sys/types.h> doesn't define. */
#cmakedefine bits64_t @bits64_t@

/* Define to `unsigned int' if <sys/types.h> doesn't define. */
#cmakedefine u_int @u_int@

/* Define to `unsigned long' if <sys/types.h> doesn't define.  */
#cmakedefine u_long @u_long@

/* Define to `int' if <sys/types.h> doesn't define. */
#cmakedefine ptrdiff_t @ptrdiff_t@

/* Define to `unsigned' if <sys/types.h> doesn't define.  */
#cmakedefine size_t @size_t@

/* Define to `int' if <sys/types.h> doesn't define. */
#cmakedefine ssize_t @ssize_t@

/* Define to `long' if <stdint.h> doesn't define. */
#cmakedefine intmax_t @intmax_t@

/* Define to `unsigned long' if <stdint.h> doesn't define. */
#cmakedefine uintmax_t @uintmax_t@

/* Define to integer type wide enough to hold a pointer if <stdint.h> doesn't define. */
#cmakedefine intptr_t @intptr_t@

/* Define to unsigned integer type wide enough to hold a pointer if <stdint.h> doesn't define. */
#cmakedefine uintptr_t @uintptr_t@

/* Define to `int' if <sys/types.h> doesn't define.  */
#cmakedefine uid_t @uid_t@

/* Define to `long' if <sys/types.h> doesn't define.  */
#cmakedefine clock_t @clock_t@

/* Define to `long' if <sys/types.h> doesn't define.  */
#cmakedefine time_t @time_t@

/* Define to `int' if <sys/types.h> doesn't define.  */
#cmakedefine gid_t @gid_t@

/* Define to `unsigned int' if <sys/socket.h> doesn't define. */
#cmakedefine socklen_t @socklen_t@

/* Define to `int' if <signal.h> doesn't define. */
#cmakedefine sig_atomic_t @sig_atomic_t@

#cmakedefine HAVE_MBSTATE_T @HAVE_MBSTATE_T@

/* Define if you have quad_t in <sys/types.h>. */
#cmakedefine HAVE_QUAD_T @HAVE_QUAD_T@

/* Define if you have wchar_t in <wctype.h>. */
#cmakedefine HAVE_WCHAR_T @HAVE_WCHAR_T@

/* Define if you have wctype_t in <wctype.h>. */
#cmakedefine HAVE_WCTYPE_T @HAVE_WCTYPE_T@

/* Define if you have wint_t in <wctype.h>. */
#cmakedefine HAVE_WINT_T @HAVE_WINT_T@

#define RLIMTYPE @RLIMTYPE@

/* Define to the type of elements in the array set by `getgroups'.
   Usually this is either `int' or `gid_t'.  */
#cmakedefine GETGROUPS_T @GETGROUPS_T@

/* Characteristics of the machine archictecture. */

/* If using the C implementation of alloca, define if you know the
   direction of stack growth for your system; otherwise it will be
   automatically deduced at run-time.
	STACK_DIRECTION > 0 => grows toward higher addresses
	STACK_DIRECTION < 0 => grows toward lower addresses
	STACK_DIRECTION = 0 => direction of growth unknown
 */
#cmakedefine STACK_DIRECTION @STACK_DIRECTION@

/* Define if the machine architecture is big-endian. */
#cmakedefine WORDS_BIGENDIAN @WORDS_BIGENDIAN@

/* Check for the presence of certain non-function symbols in the system
   libraries. */

/* Define if `sys_siglist' is declared by <signal.h> or <unistd.h>.  */
@BASH_CONFIG_LINE_HAVE_DECL_SYS_SIGLIST@
#cmakedefine SYS_SIGLIST_DECLARED @SYS_SIGLIST_DECLARED@

/* Define if `_sys_siglist' is declared by <signal.h> or <unistd.h>.  */
#cmakedefine UNDER_SYS_SIGLIST_DECLARED @UNDER_SYS_SIGLIST_DECLARED@

#cmakedefine HAVE_SYS_SIGLIST @HAVE_SYS_SIGLIST@

#cmakedefine HAVE_UNDER_SYS_SIGLIST @HAVE_UNDER_SYS_SIGLIST@

#cmakedefine HAVE_SYS_ERRLIST @HAVE_SYS_ERRLIST@

#cmakedefine HAVE_TZNAME @HAVE_TZNAME@
@BASH_CONFIG_LINE_HAVE_DECL_TZNAME@

/* Characteristics of some of the system structures. */

#cmakedefine HAVE_STRUCT_DIRENT_D_INO @HAVE_STRUCT_DIRENT_D_INO@

#cmakedefine HAVE_STRUCT_DIRENT_D_FILENO @HAVE_STRUCT_DIRENT_D_FILENO@

#cmakedefine HAVE_STRUCT_DIRENT_D_NAMLEN @HAVE_STRUCT_DIRENT_D_NAMLEN@

#cmakedefine HAVE_STRUCT_DIRENT_D_TYPE @HAVE_STRUCT_DIRENT_D_TYPE@

#cmakedefine TIOCSTAT_IN_SYS_IOCTL @TIOCSTAT_IN_SYS_IOCTL@

#cmakedefine FIONREAD_IN_SYS_IOCTL @FIONREAD_IN_SYS_IOCTL@

#cmakedefine GWINSZ_IN_SYS_IOCTL @GWINSZ_IN_SYS_IOCTL@

#cmakedefine STRUCT_WINSIZE_IN_SYS_IOCTL @STRUCT_WINSIZE_IN_SYS_IOCTL@

#cmakedefine TM_IN_SYS_TIME @TM_IN_SYS_TIME@

#cmakedefine STRUCT_WINSIZE_IN_TERMIOS @STRUCT_WINSIZE_IN_TERMIOS@

#cmakedefine SPEED_T_IN_SYS_TYPES @SPEED_T_IN_SYS_TYPES@

#cmakedefine TERMIOS_LDISC @TERMIOS_LDISC@

#cmakedefine TERMIO_LDISC @TERMIO_LDISC@

#cmakedefine HAVE_STRUCT_STAT_ST_BLOCKS @HAVE_STRUCT_STAT_ST_BLOCKS@

#cmakedefine HAVE_STRUCT_TM_TM_ZONE @HAVE_STRUCT_TM_TM_ZONE@
#cmakedefine HAVE_TM_ZONE @HAVE_TM_ZONE@

#cmakedefine HAVE_TIMEVAL @HAVE_TIMEVAL@

#cmakedefine HAVE_STRUCT_TIMEZONE @HAVE_STRUCT_TIMEZONE@

#define WEXITSTATUS_OFFSET @WEXITSTATUS_OFFSET@

#cmakedefine HAVE_STRUCT_TIMESPEC @HAVE_STRUCT_TIMESPEC@
#cmakedefine TIME_H_DEFINES_STRUCT_TIMESPEC @TIME_H_DEFINES_STRUCT_TIMESPEC@
#cmakedefine SYS_TIME_H_DEFINES_STRUCT_TIMESPEC @SYS_TIME_H_DEFINES_STRUCT_TIMESPEC@
#cmakedefine PTHREAD_H_DEFINES_STRUCT_TIMESPEC @PTHREAD_H_DEFINES_STRUCT_TIMESPEC@

#cmakedefine HAVE_STRUCT_STAT_ST_ATIM_TV_NSEC @HAVE_STRUCT_STAT_ST_ATIM_TV_NSEC@
#cmakedefine TYPEOF_STRUCT_STAT_ST_ATIM_IS_STRUCT_TIMESPEC @TYPEOF_STRUCT_STAT_ST_ATIM_IS_STRUCT_TIMESPEC@
#cmakedefine HAVE_STRUCT_STAT_ST_ATIMESPEC_TV_NSEC @HAVE_STRUCT_STAT_ST_ATIMESPEC_TV_NSEC@
#cmakedefine HAVE_STRUCT_STAT_ST_ATIMENSEC @HAVE_STRUCT_STAT_ST_ATIMENSEC@
#cmakedefine HAVE_STRUCT_STAT_ST_ATIM_ST__TIM_TV_NSEC @HAVE_STRUCT_STAT_ST_ATIM_ST__TIM_TV_NSEC@

/* Characteristics of definitions in the system header files. */

#cmakedefine HAVE_GETPW_DECLS @HAVE_GETPW_DECLS@

#cmakedefine HAVE_RESOURCE @HAVE_RESOURCE@

#cmakedefine HAVE_LIBC_FNM_EXTMATCH @HAVE_LIBC_FNM_EXTMATCH@

/* Define if you have <linux/audit.h> and it defines AUDIT_USER_TTY */
@BASH_CONFIG_LINE_HAVE_DECL_AUDIT_USER_TTY@

@BASH_CONFIG_LINE_HAVE_DECL_BRK@

@BASH_CONFIG_LINE_HAVE_DECL_CONFSTR@

@BASH_CONFIG_LINE_HAVE_DECL_PRINTF@

@BASH_CONFIG_LINE_HAVE_DECL_SBRK@

@BASH_CONFIG_LINE_HAVE_DECL_STRCPY@

@BASH_CONFIG_LINE_HAVE_DECL_STRSIGNAL@

@BASH_CONFIG_LINE_HAVE_DECL_STRTOLD@

#cmakedefine PRI_MACROS_BROKEN @PRI_MACROS_BROKEN@

#cmakedefine STRTOLD_BROKEN @STRTOLD_BROKEN@

/* Define if WCONTINUED is defined in system headers, but rejected by waitpid */
#cmakedefine WCONTINUED_BROKEN @WCONTINUED_BROKEN@

/* These are checked with BASH_CHECK_DECL */

@BASH_CONFIG_LINE_HAVE_DECL_STRTOIMAX@
@BASH_CONFIG_LINE_HAVE_DECL_STRTOL@
@BASH_CONFIG_LINE_HAVE_DECL_STRTOLL@
@BASH_CONFIG_LINE_HAVE_DECL_STRTOUL@
@BASH_CONFIG_LINE_HAVE_DECL_STRTOULL@
@BASH_CONFIG_LINE_HAVE_DECL_STRTOUMAX@

/* These are checked with BASH_FUNC_UNLOCKED_IO */

@BASH_CONFIG_LINE_HAVE_DECL_CLEARERR_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FEOF_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FERROR_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FFLUSH_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FGETS_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FPUTC_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FPUTS_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FREAD_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FWRITE_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_GETC_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_GETCHAR_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_PUTC_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_PUTCHAR_UNLOCKED@

/* Characteristics of system calls and C library functions. */

/* Define if the `getpgrp' function takes no argument.  */
#cmakedefine GETPGRP_VOID @GETPGRP_VOID@

#cmakedefine NAMED_PIPES_MISSING @NAMED_PIPES_MISSING@

#cmakedefine OPENDIR_NOT_ROBUST @OPENDIR_NOT_ROBUST@

#cmakedefine PGRP_PIPE @PGRP_PIPE@

#cmakedefine STAT_MACROS_BROKEN @STAT_MACROS_BROKEN@

#cmakedefine ULIMIT_MAXFDS @ULIMIT_MAXFDS@

#cmakedefine CAN_REDEFINE_GETENV @CAN_REDEFINE_GETENV@

#cmakedefine HAVE_STD_PUTENV @HAVE_STD_PUTENV@

#cmakedefine HAVE_STD_UNSETENV @HAVE_STD_UNSETENV@

#cmakedefine HAVE_PRINTF_A_FORMAT @HAVE_PRINTF_A_FORMAT@

/* Define if you have <langinfo.h> and nl_langinfo(CODESET). */
#cmakedefine HAVE_LANGINFO_CODESET @HAVE_LANGINFO_CODESET@

/* Characteristics of properties exported by the kernel. */

/* Define if the kernel can exec files beginning with #! */
#cmakedefine HAVE_HASH_BANG_EXEC @HAVE_HASH_BANG_EXEC@

/* Define if you have the /dev/fd devices to map open files into the file system. */
#cmakedefine HAVE_DEV_FD @HAVE_DEV_FD@

/* Defined to /dev/fd or /proc/self/fd (linux). */
#cmakedefine DEV_FD_PREFIX @DEV_FD_PREFIX@

/* Define if you have the /dev/stdin device. */
#cmakedefine HAVE_DEV_STDIN @HAVE_DEV_STDIN@

/* The type of iconv's `inbuf' argument */
@BASH_CONFIG_LINE_ICONV_CONST@

/* Type and behavior of signal handling functions. */

#cmakedefine MUST_REINSTALL_SIGHANDLERS @MUST_REINSTALL_SIGHANDLERS@

#cmakedefine HAVE_BSD_SIGNALS @HAVE_BSD_SIGNALS@

#cmakedefine HAVE_POSIX_SIGNALS @HAVE_POSIX_SIGNALS@

#cmakedefine HAVE_USG_SIGHOLD @HAVE_USG_SIGHOLD@

#cmakedefine UNUSABLE_RT_SIGNALS @UNUSABLE_RT_SIGNALS@

/* Presence of system and C library functions. */

/* Define if you have the arc4random function.  */
#cmakedefine HAVE_ARC4RANDOM @HAVE_ARC4RANDOM@

/* Define if you have the asprintf function.  */
#cmakedefine HAVE_ASPRINTF @HAVE_ASPRINTF@

/* Define if you have the bcopy function.  */
#cmakedefine HAVE_BCOPY @HAVE_BCOPY@

/* Define if you have the brk function. */
#cmakedefine HAVE_BRK @HAVE_BRK@

/* Define if you have the bzero function.  */
#cmakedefine HAVE_BZERO @HAVE_BZERO@

/* Define if you have the chown function.  */
#cmakedefine HAVE_CHOWN @HAVE_CHOWN@

/* Define if you have the clock_gettime function.  */
#cmakedefine HAVE_CLOCK_GETTIME @HAVE_CLOCK_GETTIME@

/* Define if you have the confstr function.  */
#cmakedefine HAVE_CONFSTR @HAVE_CONFSTR@

/* Define if you have the dlclose function.  */
#cmakedefine HAVE_DLCLOSE @HAVE_DLCLOSE@

/* Define if you have the dlopen function.  */
#cmakedefine HAVE_DLOPEN @HAVE_DLOPEN@

/* Define if you have the dlsym function.  */
#cmakedefine HAVE_DLSYM @HAVE_DLSYM@

/* Define if you don't have vprintf but do have _doprnt.  */
#cmakedefine HAVE_DOPRNT @HAVE_DOPRNT@

/* Define if you have the dprintf function.  */
#cmakedefine HAVE_DPRINTF @HAVE_DPRINTF@

/* Define if you have the dup2 function.  */
#cmakedefine HAVE_DUP2 @HAVE_DUP2@

/* Define if you have the eaccess function.  */
#cmakedefine HAVE_EACCESS @HAVE_EACCESS@

/* Define if you have the faccessat function.  */
#cmakedefine HAVE_FACCESSAT @HAVE_FACCESSAT@

/* Define if you have the fcntl function.  */
#cmakedefine HAVE_FCNTL @HAVE_FCNTL@

/* Define if you have the fnmatch function.  */
#cmakedefine HAVE_FNMATCH @HAVE_FNMATCH@

/* Can fnmatch be used as a fallback to match [=equiv=] with collation weights? */
#define FNMATCH_EQUIV_FALLBACK @FNMATCH_EQUIV_FALLBACK@

/* Define if you have the fpurge/__fpurge function.  */
#cmakedefine HAVE_FPURGE @HAVE_FPURGE@
#cmakedefine HAVE___FPURGE @HAVE___FPURGE@
@BASH_CONFIG_LINE_HAVE_DECL_FPURGE@

/* Define if you have the getaddrinfo function. */
#cmakedefine HAVE_GETADDRINFO @HAVE_GETADDRINFO@

/* Define if you have the getcwd function.  */
#cmakedefine HAVE_GETCWD @HAVE_GETCWD@

/* Define if you have the getentropy function.  */
#cmakedefine HAVE_GETENTROPY @HAVE_GETENTROPY@

/* Define if you have the getdtablesize function.  */
#cmakedefine HAVE_GETDTABLESIZE @HAVE_GETDTABLESIZE@

/* Define if you have the getgroups function.  */
#cmakedefine HAVE_GETGROUPS @HAVE_GETGROUPS@

/* Define if you have the gethostbyname function.  */
#cmakedefine HAVE_GETHOSTBYNAME @HAVE_GETHOSTBYNAME@

/* Define if you have the gethostname function.  */
#cmakedefine HAVE_GETHOSTNAME @HAVE_GETHOSTNAME@

/* Define if you have the getpagesize function.  */
#cmakedefine HAVE_GETPAGESIZE @HAVE_GETPAGESIZE@

/* Define if you have the getpeername function.  */
#cmakedefine HAVE_GETPEERNAME @HAVE_GETPEERNAME@

/* Define if you have the getpwent function. */
#cmakedefine HAVE_GETPWENT @HAVE_GETPWENT@

/* Define if you have the getpwnam function. */
#cmakedefine HAVE_GETPWNAM @HAVE_GETPWNAM@

/* Define if you have the getpwuid function. */
#cmakedefine HAVE_GETPWUID @HAVE_GETPWUID@

/* Define if you have the getrandom function.  */
#cmakedefine HAVE_GETRANDOM @HAVE_GETRANDOM@

/* Define if you have the getrlimit function.  */
#cmakedefine HAVE_GETRLIMIT @HAVE_GETRLIMIT@

/* Define if you have the getrusage function.  */
#cmakedefine HAVE_GETRUSAGE @HAVE_GETRUSAGE@

/* Define if you have the getservbyname function.  */
#cmakedefine HAVE_GETSERVBYNAME @HAVE_GETSERVBYNAME@

/* Define if you have the getservent function.  */
#cmakedefine HAVE_GETSERVENT @HAVE_GETSERVENT@

/* Define if you have the gettimeofday function.  */
#cmakedefine HAVE_GETTIMEOFDAY @HAVE_GETTIMEOFDAY@

/* Define if you have the getwd function.  */
#cmakedefine HAVE_GETWD @HAVE_GETWD@

/* Define if you have the iconv function.  */
#cmakedefine HAVE_ICONV @HAVE_ICONV@

/* Define if you have the imaxdiv function.  */
#cmakedefine HAVE_IMAXDIV @HAVE_IMAXDIV@

/* Define if you have the inet_aton function.  */
#cmakedefine HAVE_INET_ATON @HAVE_INET_ATON@

/* Define if you have the isascii function. */
#cmakedefine HAVE_ISASCII @HAVE_ISASCII@

/* Define if you have the isblank function.  */
#cmakedefine HAVE_ISBLANK @HAVE_ISBLANK@

/* Define if you have the isgraph function.  */
#cmakedefine HAVE_ISGRAPH @HAVE_ISGRAPH@

/* Define if you have the isprint function.  */
#cmakedefine HAVE_ISPRINT @HAVE_ISPRINT@

/* Define if you have the isspace function.  */
#cmakedefine HAVE_ISSPACE @HAVE_ISSPACE@

/* Define if you have the iswctype function.  */
#cmakedefine HAVE_ISWCTYPE @HAVE_ISWCTYPE@

/* Define if you have the iswlower function.  */
#cmakedefine HAVE_ISWLOWER @HAVE_ISWLOWER@

/* Define if you have the iswupper function.  */
#cmakedefine HAVE_ISWUPPER @HAVE_ISWUPPER@

/* Define if you have the isxdigit function.  */
#cmakedefine HAVE_ISXDIGIT @HAVE_ISXDIGIT@

/* Define if you have the kill function.  */
#cmakedefine HAVE_KILL @HAVE_KILL@

/* Define if you have the killpg function.  */
#cmakedefine HAVE_KILLPG @HAVE_KILLPG@

/* Define if you have the lstat function. */
#cmakedefine HAVE_LSTAT @HAVE_LSTAT@

/* Define if you have the locale_charset function. */
#cmakedefine HAVE_LOCALE_CHARSET @HAVE_LOCALE_CHARSET@

/* Define if you have the mbrlen function. */
#cmakedefine HAVE_MBRLEN @HAVE_MBRLEN@

/* Define if you have the mbrtowc function. */
#cmakedefine HAVE_MBRTOWC @HAVE_MBRTOWC@

/* Define if you have the mbscasecmp function. */
#cmakedefine HAVE_MBSCASECMP @HAVE_MBSCASECMP@

/* Define if you have the mbschr function. */
#cmakedefine HAVE_MBSCHR @HAVE_MBSCHR@

/* Define if you have the mbscmp function. */
#cmakedefine HAVE_MBSCMP @HAVE_MBSCMP@

/* Define if you have the mbsncmp function. */
#cmakedefine HAVE_MBSNCMP @HAVE_MBSNCMP@

/* Define if you have the mbsnrtowcs function. */
#cmakedefine HAVE_MBSNRTOWCS @HAVE_MBSNRTOWCS@

/* Define if you have the mbsrtowcs function. */
#cmakedefine HAVE_MBSRTOWCS @HAVE_MBSRTOWCS@

/* Define if you have the memfd_create function.  */
#cmakedefine HAVE_MEMFD_CREATE @HAVE_MEMFD_CREATE@

/* Define if you have the memmove function.  */
#cmakedefine HAVE_MEMMOVE @HAVE_MEMMOVE@

/* Define if you have the memset function.  */
#cmakedefine HAVE_MEMSET @HAVE_MEMSET@

/* Define if you have the mkdtemp function.  */
#cmakedefine HAVE_MKDTEMP @HAVE_MKDTEMP@

/* Define if you have the mkfifo function.  */
#cmakedefine HAVE_MKFIFO @HAVE_MKFIFO@

/* Define if you have the mkstemp function.  */
#cmakedefine HAVE_MKSTEMP @HAVE_MKSTEMP@

/* Define if you have the pathconf function. */
#cmakedefine HAVE_PATHCONF @HAVE_PATHCONF@

/* Define if you have the pselect function.  */
#cmakedefine HAVE_PSELECT @HAVE_PSELECT@

/* Define if you have the putenv function.  */
#cmakedefine HAVE_PUTENV @HAVE_PUTENV@

/* Define if you have the raise function. */
#cmakedefine HAVE_RAISE @HAVE_RAISE@

/* Define if you have the random function. */
#cmakedefine HAVE_RANDOM @HAVE_RANDOM@

/* Define if you have the readlink function. */
#cmakedefine HAVE_READLINK @HAVE_READLINK@

/* Define if you have the regcomp function. */
#cmakedefine HAVE_REGCOMP @HAVE_REGCOMP@

/* Define if you have the regexec function. */
#cmakedefine HAVE_REGEXEC @HAVE_REGEXEC@

/* Define if you have the rename function. */
#cmakedefine HAVE_RENAME @HAVE_RENAME@

/* Define if you have the sbrk function. */
#cmakedefine HAVE_SBRK @HAVE_SBRK@

/* Define if you have the select function.  */
#cmakedefine HAVE_SELECT @HAVE_SELECT@

/* Define if you have the setdtablesize function.  */
#cmakedefine HAVE_SETDTABLESIZE @HAVE_SETDTABLESIZE@

/* Define if you have the setenv function.  */
#cmakedefine HAVE_SETENV @HAVE_SETENV@

/* Define if you have the setitimer function.  */
#cmakedefine HAVE_SETITIMER @HAVE_SETITIMER@

/* Define if you have the setlinebuf function.  */
#cmakedefine HAVE_SETLINEBUF @HAVE_SETLINEBUF@

/* Define if you have the setlocale function.  */
#cmakedefine HAVE_SETLOCALE @HAVE_SETLOCALE@

/* Define if you have the setostype function.  */
#cmakedefine HAVE_SETOSTYPE @HAVE_SETOSTYPE@

/* Define if you have the setregid function.  */
#cmakedefine HAVE_SETREGID @HAVE_SETREGID@
@BASH_CONFIG_LINE_HAVE_DECL_SETREGID@

/* Define if you have the setregid function.  */
#cmakedefine HAVE_SETRESGID @HAVE_SETRESGID@
@BASH_CONFIG_LINE_HAVE_DECL_SETRESGID@

/* Define if you have the setresuid function.  */
#cmakedefine HAVE_SETRESUID @HAVE_SETRESUID@
@BASH_CONFIG_LINE_HAVE_DECL_SETRESUID@

/* Define if you have the shm_open function.  */
#cmakedefine HAVE_SHM_OPEN @HAVE_SHM_OPEN@

/* Define if you have the shm_mkstemp function.  */
#cmakedefine HAVE_SHM_MKSTEMP @HAVE_SHM_MKSTEMP@

/* Define if you have the setvbuf function.  */
#cmakedefine HAVE_SETVBUF @HAVE_SETVBUF@

/* Define if you have the siginterrupt function.  */
#cmakedefine HAVE_SIGINTERRUPT @HAVE_SIGINTERRUPT@

/* Define if you have the POSIX.1-style sigsetjmp function.  */
#cmakedefine HAVE_POSIX_SIGSETJMP @HAVE_POSIX_SIGSETJMP@

/* Define if you have the snprintf function.  */
@BASH_CONFIG_LINE_HAVE_SNPRINTF@

/* Define if you have the statfs function.  */
#cmakedefine HAVE_STATFS @HAVE_STATFS@

/* Define if you have the strcasecmp function.  */
#cmakedefine HAVE_STRCASECMP @HAVE_STRCASECMP@

/* Define if you have the strcasestr function.  */
#cmakedefine HAVE_STRCASESTR @HAVE_STRCASESTR@

/* Define if you have the strchr function.  */
#cmakedefine HAVE_STRCHR @HAVE_STRCHR@

/* Define if you have the strchrnul function.  */
#cmakedefine HAVE_STRCHRNUL @HAVE_STRCHRNUL@

/* Define if you have the strcoll function.  */
#cmakedefine HAVE_STRCOLL @HAVE_STRCOLL@

/* Define if you have the strerror function.  */
#cmakedefine HAVE_STRERROR @HAVE_STRERROR@

/* Define if you have the strftime function. */
#cmakedefine HAVE_STRFTIME @HAVE_STRFTIME@

/* Define if you have the strlcat function. */
#cmakedefine HAVE_STRLCAT @HAVE_STRLCAT@

/* Define if you have the strnlen function. */
#cmakedefine HAVE_STRNLEN @HAVE_STRNLEN@

/* Define if you have the strpbrk function. */
#cmakedefine HAVE_STRPBRK @HAVE_STRPBRK@

/* Define if you have the strstr function. */
#cmakedefine HAVE_STRSTR @HAVE_STRSTR@

/* Define if you have the strtod function. */
#cmakedefine HAVE_STRTOD @HAVE_STRTOD@

/* Define if you have the strtoimax function. */
#cmakedefine HAVE_STRTOIMAX @HAVE_STRTOIMAX@

/* Define if you have the strtol function. */
#cmakedefine HAVE_STRTOL @HAVE_STRTOL@

/* Define if you have the strtoll function. */
#cmakedefine HAVE_STRTOLL @HAVE_STRTOLL@

/* Define if you have the strtoul function. */
#cmakedefine HAVE_STRTOUL @HAVE_STRTOUL@

/* Define if you have the strtoull function. */
#cmakedefine HAVE_STRTOULL @HAVE_STRTOULL@

/* Define if you have the strtoumax function. */
#cmakedefine HAVE_STRTOUMAX @HAVE_STRTOUMAX@

/* Define if you have the strsignal function or macro. */
#cmakedefine HAVE_STRSIGNAL @HAVE_STRSIGNAL@

/* Define if you have the sysconf function. */
#cmakedefine HAVE_SYSCONF @HAVE_SYSCONF@

/* Define if you have the syslog function. */
#cmakedefine HAVE_SYSLOG @HAVE_SYSLOG@

/* Define if you have the tcgetattr function.  */
#cmakedefine HAVE_TCGETATTR @HAVE_TCGETATTR@

/* Define if you have the tcgetpgrp function.  */
#cmakedefine HAVE_TCGETPGRP @HAVE_TCGETPGRP@

/* Define if you have the tcgetwinsize function.  */
#cmakedefine HAVE_TCGETWINSIZE @HAVE_TCGETWINSIZE@

/* Define if you have the tcsetwinsize function.  */
#cmakedefine HAVE_TCSETWINSIZE @HAVE_TCSETWINSIZE@

/* Define if you have the times function.  */
#cmakedefine HAVE_TIMES @HAVE_TIMES@

/* Define if you have the towlower function.  */
#cmakedefine HAVE_TOWLOWER @HAVE_TOWLOWER@

/* Define if you have the towupper function.  */
#cmakedefine HAVE_TOWUPPER @HAVE_TOWUPPER@

/* Define if you have the ttyname function.  */
#cmakedefine HAVE_TTYNAME @HAVE_TTYNAME@

/* Define if you have the tzset function. */
#cmakedefine HAVE_TZSET @HAVE_TZSET@

/* Define if you have the ulimit function. */
#cmakedefine HAVE_ULIMIT @HAVE_ULIMIT@

/* Define if you have the uname function. */
#cmakedefine HAVE_UNAME @HAVE_UNAME@

/* Define if you have the unsetenv function.  */
#cmakedefine HAVE_UNSETENV @HAVE_UNSETENV@

/* Define if you have the vasprintf function.  */
#cmakedefine HAVE_VASPRINTF @HAVE_VASPRINTF@

/* Define if you have the vprintf function.  */
#cmakedefine HAVE_VPRINTF @HAVE_VPRINTF@

/* Define if you have the vsnprintf function.  */
@BASH_CONFIG_LINE_HAVE_VSNPRINTF@

/* Define if you have the waitpid function. */
#cmakedefine HAVE_WAITPID @HAVE_WAITPID@

/* Define if you have the wait3 function.  */
#cmakedefine HAVE_WAIT3 @HAVE_WAIT3@

/* Define if you have the wcrtomb function.  */
#cmakedefine HAVE_WCRTOMB @HAVE_WCRTOMB@

/* Define if you have the wcscoll function.  */
#cmakedefine HAVE_WCSCOLL @HAVE_WCSCOLL@

/* Define if you have the wcsdup function.  */
#cmakedefine HAVE_WCSDUP @HAVE_WCSDUP@

/* Define if you have the wcsnrtombs function.  */
#cmakedefine HAVE_WCSNRTOMBS @HAVE_WCSNRTOMBS@

/* Define if you have the wctype function.  */
#cmakedefine HAVE_WCTYPE @HAVE_WCTYPE@

/* Define if you have the wcswidth function.  */
#cmakedefine HAVE_WCSWIDTH @HAVE_WCSWIDTH@

/* Define if you have the wcwidth function.  */
#cmakedefine HAVE_WCWIDTH @HAVE_WCWIDTH@

/* and if it works */
#cmakedefine WCWIDTH_BROKEN @WCWIDTH_BROKEN@

/* Presence of certain system include files. */

/* Define if you have the <arpa/inet.h> header file. */
#cmakedefine HAVE_ARPA_INET_H @HAVE_ARPA_INET_H@

/* Define if you have the <dirent.h> header file.  */
#cmakedefine HAVE_DIRENT_H @HAVE_DIRENT_H@

/* Define if you have the <dlfcn.h> header file.  */
#cmakedefine HAVE_DLFCN_H @HAVE_DLFCN_H@

/* Define if you have the <grp.h> header file.  */
#cmakedefine HAVE_GRP_H @HAVE_GRP_H@

/* Define if you have the <inttypes.h> header file. */
#cmakedefine HAVE_INTTYPES_H @HAVE_INTTYPES_H@

/* Define if you have the <langinfo.h> header file.  */
#cmakedefine HAVE_LANGINFO_H @HAVE_LANGINFO_H@

/* Define if you have the <libaudit.h> header file. */
#cmakedefine HAVE_LIBAUDIT_H @HAVE_LIBAUDIT_H@

/* Define if you have the <libintl.h> header file. */
#cmakedefine HAVE_LIBINTL_H @HAVE_LIBINTL_H@

/* Define if you have the <limits.h> header file.  */
#cmakedefine HAVE_LIMITS_H @HAVE_LIMITS_H@

/* Define if you have the <locale.h> header file.  */
#cmakedefine HAVE_LOCALE_H @HAVE_LOCALE_H@

/* Define if you have the <mbstr.h> header file.  */
#cmakedefine HAVE_MBSTR_H @HAVE_MBSTR_H@

/* Define if you have the <ndir.h> header file.  */
#cmakedefine HAVE_NDIR_H @HAVE_NDIR_H@

/* Define if you have the <netdh.h> header file. */
#cmakedefine HAVE_NETDB_H @HAVE_NETDB_H@

/* Define if you have the <netinet/in.h> header file. */
#cmakedefine HAVE_NETINET_IN_H @HAVE_NETINET_IN_H@

/* Define if you have the <pwd.h> header file. */
#cmakedefine HAVE_PWD_H @HAVE_PWD_H@

/* Define if you have the <regex.h> header file. */
#cmakedefine HAVE_REGEX_H @HAVE_REGEX_H@

/* Define if you have the <stdlib.h> header file.  */
#cmakedefine HAVE_STDLIB_H @HAVE_STDLIB_H@

/* Define if you have the <stdarg.h> header file.  */
#cmakedefine HAVE_STDARG_H @HAVE_STDARG_H@

/* Define if you have the <string.h> header file.  */
#cmakedefine HAVE_STRING_H @HAVE_STRING_H@

/* Define if you have the <strings.h> header file.  */
#cmakedefine HAVE_STRINGS_H @HAVE_STRINGS_H@

/* Define if you have the <memory.h> header file.  */
#cmakedefine HAVE_MEMORY_H @HAVE_MEMORY_H@

/* Define if you have the <stdbool.h> header file. */
#cmakedefine HAVE_STDBOOL_H @HAVE_STDBOOL_H@

/* Define if you have the <stddef.h> header file. */
#cmakedefine HAVE_STDDEF_H @HAVE_STDDEF_H@

/* Define if you have the <stdint.h> header file. */
#cmakedefine HAVE_STDINT_H @HAVE_STDINT_H@

/* Define if you have the <syslog.h> header file. */
#cmakedefine HAVE_SYSLOG_H @HAVE_SYSLOG_H@

/* Define if you have the <sys/dir.h> header file.  */
#cmakedefine HAVE_SYS_DIR_H @HAVE_SYS_DIR_H@

/* Define if you have the <sys/file.h> header file.  */
#cmakedefine HAVE_SYS_FILE_H @HAVE_SYS_FILE_H@

/* Define if you have the <sys/ioctl.h> header file.  */
#cmakedefine HAVE_SYS_IOCTL_H @HAVE_SYS_IOCTL_H@

/* Define if you have the <sys/mman.h> header file.  */
#cmakedefine HAVE_SYS_MMAN_H @HAVE_SYS_MMAN_H@

/* Define if you have the <sys/ndir.h> header file.  */
#cmakedefine HAVE_SYS_NDIR_H @HAVE_SYS_NDIR_H@

/* Define if you have the <sys/param.h> header file.  */
#cmakedefine HAVE_SYS_PARAM_H @HAVE_SYS_PARAM_H@

/* Define if you have the <sys/pte.h> header file.  */
#cmakedefine HAVE_SYS_PTE_H @HAVE_SYS_PTE_H@

/* Define if you have the <sys/ptem.h> header file.  */
#cmakedefine HAVE_SYS_PTEM_H @HAVE_SYS_PTEM_H@

/* Define if you have the <sys/random.h> header file.  */
#cmakedefine HAVE_SYS_RANDOM_H @HAVE_SYS_RANDOM_H@

/* Define if you have the <sys/resource.h> header file.  */
#cmakedefine HAVE_SYS_RESOURCE_H @HAVE_SYS_RESOURCE_H@

/* Define if you have the <sys/select.h> header file.  */
#cmakedefine HAVE_SYS_SELECT_H @HAVE_SYS_SELECT_H@

/* Define if you have the <sys/socket.h> header file.  */
#cmakedefine HAVE_SYS_SOCKET_H @HAVE_SYS_SOCKET_H@

/* Define if you have the <sys/stat.h> header file. */
#cmakedefine HAVE_SYS_STAT_H @HAVE_SYS_STAT_H@

/* Define if you have the <sys/stream.h> header file.  */
#cmakedefine HAVE_SYS_STREAM_H @HAVE_SYS_STREAM_H@

/* Define if you have <sys/time.h> */
#cmakedefine HAVE_SYS_TIME_H @HAVE_SYS_TIME_H@

/* Define if you have <sys/times.h> */
#cmakedefine HAVE_SYS_TIMES_H @HAVE_SYS_TIMES_H@

/* Define if you have the <sys/types.h> header file. */
#cmakedefine HAVE_SYS_TYPES_H @HAVE_SYS_TYPES_H@

/* Define if you have <sys/wait.h> that is POSIX.1 compatible.  */
#cmakedefine HAVE_SYS_WAIT_H @HAVE_SYS_WAIT_H@

/* Define if you have the <termcap.h> header file.  */
#cmakedefine HAVE_TERMCAP_H @HAVE_TERMCAP_H@

/* Define if you have the <termio.h> header file.  */
#cmakedefine HAVE_TERMIO_H @HAVE_TERMIO_H@

/* Define if you have the <termios.h> header file.  */
#cmakedefine HAVE_TERMIOS_H @HAVE_TERMIOS_H@

/* Define if you have the <ulimit.h> header file.  */
#cmakedefine HAVE_ULIMIT_H @HAVE_ULIMIT_H@

/* Define if you have the <unistd.h> header file.  */
#cmakedefine HAVE_UNISTD_H @HAVE_UNISTD_H@

/* Define if you have the <varargs.h> header file.  */
#cmakedefine HAVE_VARARGS_H @HAVE_VARARGS_H@

/* Define if you have the <wchar.h> header file.  */
#cmakedefine HAVE_WCHAR_H @HAVE_WCHAR_H@

/* Define if you have the <varargs.h> header file.  */
#cmakedefine HAVE_WCTYPE_H @HAVE_WCTYPE_H@

/* Presence of certain system libraries. */

#cmakedefine HAVE_LIBDL @HAVE_LIBDL@

#cmakedefine HAVE_LIBSUN @HAVE_LIBSUN@

#cmakedefine HAVE_LIBSOCKET @HAVE_LIBSOCKET@

/* Are we running the GNU C library, version 2.1 or later? */
#cmakedefine GLIBC21 @GLIBC21@

/* Are we running SVR5 (UnixWare 7)? */
#cmakedefine SVR5 @SVR5@

/* Are we running SVR4.2? */
#cmakedefine SVR4_2 @SVR4_2@

/* Are we running some version of SVR4? */
#cmakedefine SVR4 @SVR4@

/* Define if job control is unusable or unsupported. */
#cmakedefine JOB_CONTROL_MISSING @JOB_CONTROL_MISSING@

/* Do we need to define _KERNEL to get the RLIMIT_* defines from
   <sys/resource.h>? */
#cmakedefine RLIMIT_NEEDS_KERNEL @RLIMIT_NEEDS_KERNEL@

/* Number of bits in a file offset, on hosts where this is settable. */
#cmakedefine _FILE_OFFSET_BITS @_FILE_OFFSET_BITS@

/* Define for large files on AIX-style hosts. */
#cmakedefine _LARGE_FILES @_LARGE_FILES@

/* Do strcoll(3) and strcmp(3) give different results in the default locale? */
#cmakedefine STRCOLL_BROKEN @STRCOLL_BROKEN@

#cmakedefine DUP2_BROKEN @DUP2_BROKEN@

#cmakedefine GETCWD_BROKEN @GETCWD_BROKEN@

#cmakedefine DEV_FD_STAT_BROKEN @DEV_FD_STAT_BROKEN@

/* An array implementation that prioritizes speed (O(1) access) over space,
   in array2.c */
#cmakedefine ALT_ARRAY_IMPLEMENTATION @ALT_ARRAY_IMPLEMENTATION@

/* Support for $"..." translatable strings. */
#cmakedefine TRANSLATABLE_STRINGS @TRANSLATABLE_STRINGS@

/* Additional defines for configuring lib/intl, maintained by autoscan/autoheader */

/* System characteristics */
#cmakedefine HAVE_LC_MESSAGE @HAVE_LC_MESSAGE@
#cmakedefine HAVE_LOCALE_NULL @HAVE_LOCALE_NULL@
#cmakedefine HAVE_NAMELESS_LOCALES @HAVE_NAMELESS_LOCALES@
#cmakedefine HAVE_PER_THREAD_LOCALE @HAVE_PER_THREAD_LOCALE@
#cmakedefine HAVE_SOLARIS114_LOCALES @HAVE_SOLARIS114_LOCALES@

/* Compiler characteristics */
#cmakedefine FLEXIBLE_ARRAY_MEMBER @FLEXIBLE_ARRAY_MEMBER@

@BASH_CONFIG_LINE_HAVE_VISIBILITY@

#cmakedefine HAVE_BUILTIN_EXPECT @HAVE_BUILTIN_EXPECT@

#cmakedefine HAVE_WEAK_SYMBOLS @HAVE_WEAK_SYMBOLS@

#define _GL_ATTRIBUTE_MALLOC
#define _GL_ATTRIBUTE_DEALLOC_FREE
#define _GL_ATTRIBUTE_FALLTHROUGH
#define _GL_ATTRIBUTE_PURE
#define _GL_UNUSED

#define _GL_INLINE_HEADER_BEGIN
#define _GL_INLINE_HEADER_END
#define _GL_EXTERN_INLINE

/* Define if you have the <argz.h> header file. */
#cmakedefine HAVE_ARGZ_H @HAVE_ARGZ_H@

/* Define if you have the <errno.h> header file. */
#cmakedefine HAVE_ERRNO_H @HAVE_ERRNO_H@

/* Define if you have the <fcntl.h> header file. */
#cmakedefine HAVE_FCNTL_H @HAVE_FCNTL_H@

#cmakedefine HAVE_INTTYPES_H_WITH_UINTMAX @HAVE_INTTYPES_H_WITH_UINTMAX@

/* Define if you have the <malloc.h> header file. */
#cmakedefine HAVE_MALLOC_H @HAVE_MALLOC_H@

#cmakedefine HAVE_STDINT_H_WITH_UINTMAX @HAVE_STDINT_H_WITH_UINTMAX@

/* Define if you have the <stdio_ext.h> header file. */
#cmakedefine HAVE_STDIO_EXT_H @HAVE_STDIO_EXT_H@

/* Define if you have the <threads.h> header file. */
#cmakedefine HAVE_THREADS_H @HAVE_THREADS_H@

/* Define if you have the <xlocale.h> header file.  */
#cmakedefine HAVE_XLOCALE_H @HAVE_XLOCALE_H@

/* Declarations */
@BASH_CONFIG_LINE_HAVE_DECL_FEOF_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL_FGETS_UNLOCKED@
@BASH_CONFIG_LINE_HAVE_DECL__SNPRINTF@
@BASH_CONFIG_LINE_HAVE_DECL__SNWPRINTF@

/* Define if you have the `dcgettext' function. */
#cmakedefine HAVE_DCGETTEXT @HAVE_DCGETTEXT@

#cmakedefine HAVE_GETUID @HAVE_GETUID@
#cmakedefine HAVE_GETEUID @HAVE_GETEUID@

#cmakedefine HAVE_GETGID @HAVE_GETGID@
#cmakedefine HAVE_GETEGID @HAVE_GETEGID@

#cmakedefine HAVE_GETLOCALENAME_L @HAVE_GETLOCALENAME_L@
#cmakedefine HAVE_GOOD_USELOCALE @HAVE_GOOD_USELOCALE@
#cmakedefine HAVE_ICONV @HAVE_ICONV@

/* Define if you have the `localeconv' function. */
#cmakedefine HAVE_LOCALECONV @HAVE_LOCALECONV@

/* Define if your system has a working `malloc' function. */
/* #undef HAVE_MALLOC */

/* Define if you have the `mempcpy' function. */
#cmakedefine HAVE_MEMPCPY @HAVE_MEMPCPY@

/* Define if you have a working `mmap' system call. */
#cmakedefine HAVE_MMAP @HAVE_MMAP@

/* Define if you have the `mremap' function. */
#cmakedefine HAVE_MREMAP @HAVE_MREMAP@

/* Define if you have the `munmap' function. */
#cmakedefine HAVE_MUNMAP @HAVE_MUNMAP@

/* Define if you have the `nanosleep' function. */
#cmakedefine HAVE_NANOSLEEP @HAVE_NANOSLEEP@

/* Define if you have the `newlocale' function. */
#cmakedefine HAVE_NEWLOCALE @HAVE_NEWLOCALE@

/* Define if you have the `nl_langinfo' function. */
#cmakedefine HAVE_NL_LANGINFO @HAVE_NL_LANGINFO@

#cmakedefine HAVE_POSIX_PRINTF @HAVE_POSIX_PRINTF@

#cmakedefine HAVE_PTHREAD_API @HAVE_PTHREAD_API@
#cmakedefine HAVE_PTHREAD_MUTEX_RECURSIVE @HAVE_PTHREAD_MUTEX_RECURSIVE@
#cmakedefine HAVE_PTHREAD_RWLOCK @HAVE_PTHREAD_RWLOCK@
#cmakedefine HAVE_PTHREAD_RWLOCK_RDLOCK_PREFER_WRITER @HAVE_PTHREAD_RWLOCK_RDLOCK_PREFER_WRITER@

#cmakedefine HAVE_SNPRINTF_RETVAL_C99 @HAVE_SNPRINTF_RETVAL_C99@
#cmakedefine HAVE_SNPRINTF_TRUNCATION_C99 @HAVE_SNPRINTF_TRUNCATION_C99@

/* Define if you have the `stpcpy' function. */
#cmakedefine HAVE_STPCPY @HAVE_STPCPY@

/* Define if you have the `strcspn' function. */
#cmakedefine HAVE_STRCSPN @HAVE_STRCSPN@

/* Define if you have the `strdup' function. */
#cmakedefine HAVE_STRDUP @HAVE_STRDUP@

#cmakedefine HAVE_TSEARCH @HAVE_TSEARCH@

/* Define if you have the `uselocale' function. */
#cmakedefine HAVE_USELOCALE @HAVE_USELOCALE@
#cmakedefine HAVE_WORKING_USELOCALE @HAVE_WORKING_USELOCALE@

#cmakedefine HAVE_WCSLEN @HAVE_WCSLEN@
#cmakedefine HAVE_WCSNLEN @HAVE_WCSNLEN@

/* Define if you have the `wprintf' function. */
#cmakedefine HAVE_WPRINTF @HAVE_WPRINTF@

/* Define if you have the `__argz_count' function. */
#cmakedefine HAVE___ARGZ_COUNT @HAVE___ARGZ_COUNT@

/* Define if you have the `__argz_next' function. */
#cmakedefine HAVE___ARGZ_NEXT @HAVE___ARGZ_NEXT@

/* Define if you have the `__argz_stringify' function. */
#cmakedefine HAVE___ARGZ_STRINGIFY @HAVE___ARGZ_STRINGIFY@

#cmakedefine HAVE___FSETLOCKING @HAVE___FSETLOCKING@

/* macOS specific defines */

#cmakedefine HAVE_CFLOCALECOPYPREFERREDLANGUAGES @HAVE_CFLOCALECOPYPREFERREDLANGUAGES@

#cmakedefine HAVE_CFPREFERENCESCOPYAPPVALUE @HAVE_CFPREFERENCESCOPYAPPVALUE@

/* End additions for lib/intl */

#include "config-bot.h"

#endif /* _CONFIG_H_ */
