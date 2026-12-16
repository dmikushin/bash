# BASH_GNU_GETTEXT([use-libtool], [need-ngettext], [lib/intl]): the gettext
# section of configure, with the gnulib checks it pulls in. Most of what it
# defines is read only by lib/intl, the GNU gettext bash carries for systems
# whose C library has none; it decides whether that library is built.

option(BASH_NLS "use Native Language Support" ON)
set(USE_NLS ${BASH_NLS})

# gl_GLIBC2
bash_egrep_cpp(ac_cv_gnu_library_2 "Lucky GNU user" [[#include <features.h>
#ifdef __GNU_LIBRARY__
 #if (__GLIBC__ >= 2) && !defined __UCLIBC__
  Lucky GNU user
 #endif
#endif
]])

# gl_VISIBILITY
set(HAVE_VISIBILITY 0)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  bash_program(_text "" "")
  set(BASH_TRY_FLAGS -Werror)
  bash_try(COMPILE gl_cv_cc_vis_werror "${_text}")
  # -Werror catches the compilers (Cygwin 1.7) that only warn that the
  # attribute is ignored at the first function definition.
  set(BASH_TRY_FLAGS -fvisibility=hidden)
  if(gl_cv_cc_vis_werror)
    list(APPEND BASH_TRY_FLAGS -Werror)
  endif()
  bash_program(_text "extern __attribute__((__visibility__(\"hidden\"))) int hiddenvar;
              extern __attribute__((__visibility__(\"default\"))) int exportedvar;
              extern __attribute__((__visibility__(\"hidden\"))) int hiddenfunc (void);
              extern __attribute__((__visibility__(\"default\"))) int exportedfunc (void);
              void dummyfunc (void) {}" "")
  bash_try(COMPILE gl_cv_cc_visibility "${_text}")
  set(BASH_TRY_FLAGS "")
  if(gl_cv_cc_visibility)
    set(HAVE_VISIBILITY 1)
  endif()
endif()
bash_define(HAVE_VISIBILITY ${HAVE_VISIBILITY})

bash_check_type(size_t "unsigned int")

# gl_STDINT_H / gl_INTTYPES_H: the header declares uintmax_t.
foreach(_header stdint inttypes)
  string(TOUPPER "${_header}" _id)
  bash_program(_text "#include <sys/types.h>\n#include <${_header}.h>" "uintmax_t i = (uintmax_t) -1; return !i;")
  bash_try(COMPILE gl_cv_header_${_header}_h "${_text}")
  if(_header STREQUAL "stdint" AND gl_cv_header_stdint_h)
    bash_define(HAVE_STDINT_H_WITH_UINTMAX)
  endif()
  if(_header STREQUAL "stdint")
    # AC_FUNC_ALLOCA and the AC_CHECK_FUNCS_ONCE list come between the two.
    bash_func_alloca()
    bash_check_funcs(getpagesize symlink uselocale vprintf alarm fpurge __fpurge
      snprintf vsnprintf)
    bash_func_mmap()
    # gt_INTDIV0
    bash_try(RUN gt_cv_int_divbyzero_sigfpe [[
#include <stdlib.h> /* for exit() */
#include <signal.h>
#if !(defined _WIN32 && !defined __CYGWIN__)
#include <unistd.h> /* for _exit() */
#endif

static void
sigfpe_handler (int sig)
{
  /* Exit with code 0 if SIGFPE, with code 1 if any other signal.  */
  _exit (sig != SIGFPE);
}

int x = 1;
int y = 0;
int z;
int inan;

int main ()
{
  signal (SIGFPE, sigfpe_handler);
/* IRIX and AIX (when "xlc -qcheck" is used) yield signal SIGTRAP.  */
#if (defined (__sgi) || defined (_AIX)) && defined (SIGTRAP)
  signal (SIGTRAP, sigfpe_handler);
#endif
/* Linux/SPARC yields signal SIGILL.  */
#if defined (__sparc__) && defined (__linux__)
  signal (SIGILL, sigfpe_handler);
#endif

  z = x / y;
  inan = y / y;
  exit (2);
}
]])
    if(gt_cv_int_divbyzero_sigfpe)
      bash_define(INTDIV0_RAISES_SIGFPE 1)
    else()
      bash_define(INTDIV0_RAISES_SIGFPE 0)
    endif()
  endif()
endforeach()
if(gl_cv_header_inttypes_h)
  bash_define(HAVE_INTTYPES_H_WITH_UINTMAX)
endif()

# gl_AC_TYPE_UINTMAX_T
bash_type_long_long_int()
if(gl_cv_header_inttypes_h OR gl_cv_header_stdint_h)
  bash_define(HAVE_UINTMAX_T)
elseif(ac_cv_type_unsigned_long_long_int)
  bash_define(uintmax_t "unsigned long long")
else()
  bash_define(uintmax_t "unsigned long")
endif()

# gl_WEAK_SYMBOLS
if(NOT DEFINED CACHE{gl_cv_have_weak})
  if(host_os MATCHES "^cygwin")
    # weak references crash at runtime there (Cygwin 3.2.0, gcc 10.2)
    set(_weak no)
  else()
    set(_weak no)
    bash_program(_text "extern void xyzzy ();\n#pragma weak xyzzy" "xyzzy();")
    bash_try(LINK _bash_weak_xyzzy_links "${_text}")
    if(_bash_weak_xyzzy_links)
      bash_try(RUN _bash_weak_fputs [[#include <stdio.h>
#pragma weak fputs
int main ()
{
  return (fputs == NULL);
}
]])
      set(_weak ${_bash_weak_fputs})
    endif()
  endif()
  # When linking statically, weak symbols don't work.
  if("-static" IN_LIST BASH_CHECK_LINK_OPTIONS)
    set(_weak no)
  endif()
  # FreeBSD 11: a weak symbol fails to link against a shared library that
  # depends on the library defining it.
  if(_weak AND host_os MATCHES "^(freebsd|dragonfly|midnightbsd)")
    set(_dir "${CMAKE_BINARY_DIR}/CMakeFiles/bash-weak")
    file(MAKE_DIRECTORY "${_dir}")
    file(WRITE "${_dir}/conftest1.c" "")
    file(WRITE "${_dir}/conftest2.c" [[#include <pthread.h>
#pragma weak pthread_mutexattr_gettype
int main ()
{
  return (pthread_mutexattr_gettype != NULL);
}
]])
    separate_arguments(_flags NATIVE_COMMAND "${CMAKE_C_FLAGS}")
    execute_process(COMMAND ${CMAKE_C_COMPILER} ${_flags} -fPIC -shared -o libempty.so conftest1.c -lpthread
      WORKING_DIRECTORY "${_dir}" OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND ${CMAKE_C_COMPILER} ${_flags} -o conftest conftest2.c libempty.so
      WORKING_DIRECTORY "${_dir}" RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_QUIET)
    file(REMOVE_RECURSE "${_dir}")
    if(NOT _rc EQUAL 0)
      set(_weak no)
    endif()
  endif()
  set(gl_cv_have_weak ${_weak} CACHE INTERNAL "")
endif()
if(gl_cv_have_weak)
  bash_define(HAVE_WEAK_SYMBOLS)
endif()

# gl_THREADLIB: the POSIX threads API, the one lib/intl locks with.
bash_check_headers(pthread.h)
set(LIBMULTITHREAD "")
set(LIBTHREAD "")
if(HAVE_PTHREAD_H)
  bash_program(_text "#include <pthread.h>
               pthread_mutex_t m;
               pthread_mutexattr_t ma;" "pthread_mutex_lock (&m);
               pthread_mutexattr_init (&ma);")
  bash_try(LINK _bash_pthread_in_libc "${_text}")
  bash_check_lib(pthread pthread_kill)
  if(ac_cv_lib_pthread_pthread_kill)
    set(LIBMULTITHREAD pthread)
    set(_pthread_api yes)
  elseif(_bash_pthread_in_libc)
    set(_pthread_api yes)
  else()
    bash_check_lib(c_r pthread_kill)
    if(ac_cv_lib_c_r_pthread_kill)
      set(LIBMULTITHREAD c_r)
      set(_pthread_api yes)
    endif()
  endif()
  # What a program using lib/intl links with (gnulib's LIBTHREAD): nothing
  # when libc has the mutexes, as glibc 2.34 and later do.
  if(_bash_pthread_in_libc)
    set(LIBTHREAD "")
  else()
    set(LIBTHREAD ${LIBMULTITHREAD})
  endif()
  if(_pthread_api)
    bash_define(HAVE_PTHREAD_API)
    bash_type_exists(ac_cv_type_pthread_rwlock_t pthread_rwlock_t "#include <pthread.h>\n")
    if(ac_cv_type_pthread_rwlock_t)
      bash_define(HAVE_PTHREAD_RWLOCK)
      set(_save "${BASH_CHECK_LIBS}")
      list(APPEND BASH_CHECK_LIBS ${LIBMULTITHREAD})
      bash_check_source(_text pthread_rwlock_rdlock_prefer_writer.c)
      bash_try(RUN gl_cv_pthread_rwlock_rdlock_prefer_writer "${_text}")
      set(BASH_CHECK_LIBS "${_save}")
      if(gl_cv_pthread_rwlock_rdlock_prefer_writer)
        bash_define(HAVE_PTHREAD_RWLOCK_RDLOCK_PREFER_WRITER)
      endif()
    endif()
    # glibc defines PTHREAD_MUTEX_RECURSIVE as enum, not as a macro.
    bash_program(_text "\n      #include <pthread.h>" "
#if __FreeBSD__ == 4
error \"No, in FreeBSD 4.0 recursive mutexes actually don't work.\"
#elif (defined __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ \\
       && __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ < 1070)
error \"No, in Mac OS X < 10.7 recursive mutexes actually don't work.\"
#else
int x = (int)PTHREAD_MUTEX_RECURSIVE;
return !x;
#endif
")
    bash_try(COMPILE _bash_pthread_mutex_recursive "${_text}")
    if(_bash_pthread_mutex_recursive)
      bash_define(HAVE_PTHREAD_MUTEX_RECURSIVE)
    endif()
  endif()
endif()

# AM_ICONV: iconv in libc, else in an installed libiconv; whether it works;
# whether its declaration needs const.
set(LIBICONV "")
bash_program(_iconv_link "#include <stdlib.h>\n#include <iconv.h>" "iconv_t cd = iconv_open(\"\",\"\");
           iconv(cd,NULL,NULL,NULL,NULL);
           iconv_close(cd);")
find_library(BASH_ICONV_LIBRARY iconv)
if(NOT DEFINED CACHE{am_cv_func_iconv})
  set(_iconv "no, consider installing GNU libiconv")
  set(_lib no)
  bash_try(LINK _bash_iconv_in_libc "${_iconv_link}")
  if(_bash_iconv_in_libc)
    set(_iconv yes)
  elseif(BASH_ICONV_LIBRARY)
    set(_save "${BASH_CHECK_LIBS}")
    list(APPEND BASH_CHECK_LIBS ${BASH_ICONV_LIBRARY})
    bash_try(LINK _bash_iconv_in_libiconv "${_iconv_link}")
    set(BASH_CHECK_LIBS "${_save}")
    if(_bash_iconv_in_libiconv)
      set(_iconv yes)
      set(_lib yes)
    endif()
  endif()
  set(am_cv_func_iconv "${_iconv}" CACHE INTERNAL "")
  set(am_cv_lib_iconv ${_lib} CACHE INTERNAL "")
endif()
if(am_cv_lib_iconv)
  set(LIBICONV ${BASH_ICONV_LIBRARY})
endif()
if(am_cv_func_iconv STREQUAL "yes")
  if(NOT DEFINED CACHE{am_cv_func_iconv_works})
    set(_save "${BASH_CHECK_LIBS}")
    list(APPEND BASH_CHECK_LIBS ${LIBICONV})
    bash_check_source(_iconv func_iconv_works.c)
    set(_works no)
    foreach(_const "" const)
      string(REPLACE "@BASH_ICONV_CONST_TRY@" "${_const}" _text "${_iconv}")
      bash_try(RUN _bash_iconv_works_${_const} "${_text}")
      if(_bash_iconv_works_${_const})
        set(_works yes)
        break()
      endif()
    endforeach()
    set(BASH_CHECK_LIBS "${_save}")
    set(am_cv_func_iconv_works ${_works} CACHE INTERNAL "")
  endif()
  if(am_cv_func_iconv_works STREQUAL "no")
    set(am_cv_func_iconv no)
  endif()
endif()
if(am_cv_func_iconv STREQUAL "yes")
  bash_define(HAVE_ICONV)
else()
  set(LIBICONV "")
endif()
if(am_cv_func_iconv STREQUAL "yes")
  bash_program(_text "#include <stdlib.h>
#include <iconv.h>
extern
#ifdef __cplusplus
\"C\"
#endif
size_t iconv (iconv_t cd, char * *inbuf, size_t *inbytesleft, char * *outbuf, size_t *outbytesleft);" "")
  bash_try(COMPILE gl_cv_iconv_nonconst "${_text}")
else()
  # the POSIX declaration, without const, when there is no iconv
  set(gl_cv_iconv_nonconst yes)
endif()
if(gl_cv_iconv_nonconst)
  bash_define(ICONV_CONST "")
else()
  bash_define(ICONV_CONST const)
endif()

# gl_BUILTIN_EXPECT
bash_program(_text "int foo (int a) { a = __builtin_expect (a, 10); return a == 10 ? 0 : 1; }" "")
bash_try(LINK gl_cv_builtin_expect "${_text}")
if(gl_cv_builtin_expect)
  bash_define(HAVE_BUILTIN_EXPECT)
endif()

bash_check_headers(inttypes.h unistd.h sys/param.h)
bash_check_funcs(getcwd getegid geteuid getgid getuid mempcpy munmap stpcpy
  strcasecmp tsearch __fsetlocking)
bash_check_decls(feof_unlocked fgets_unlocked)
bash_check_funcs(localeconv)

# gt_TYPE_WCHAR_T, gt_TYPE_WINT_T, gt_TYPE_INTMAX_T
bash_program(_text "#include <stddef.h>
            wchar_t foo = (wchar_t)'\\0';" "")
bash_try(COMPILE gt_cv_c_wchar_t "${_text}")
if(gt_cv_c_wchar_t)
  bash_define(HAVE_WCHAR_T)
endif()
bash_program(_text "#include <wchar.h>
            wint_t foo = (wchar_t)'\\0';" "")
bash_try(COMPILE gt_cv_c_wint_t "${_text}")
if(gt_cv_c_wint_t)
  bash_define(HAVE_WINT_T)
endif()
bash_program(_text "
#include <stddef.h>
#include <stdlib.h>
#if HAVE_STDINT_H_WITH_UINTMAX
#include <stdint.h>
#endif
#if HAVE_INTTYPES_H_WITH_UINTMAX
#include <inttypes.h>
#endif
" "intmax_t x = -1;
            return !x;")
bash_try(COMPILE gt_cv_c_intmax_t "${_text}")
if(gt_cv_c_intmax_t)
  bash_define(HAVE_INTMAX_T)
endif()

# gt_PRINTF_POSIX
bash_egrep_cpp(_bash_printf_notposix "notposix" "
#if defined __NetBSD__ || defined __BEOS__ || defined _MSC_VER || defined __MINGW32__ || defined __CYGWIN__
  notposix
#endif
")
if(NOT _bash_printf_notposix)
  bash_try(RUN gt_cv_func_printf_posix [[
#include <stdio.h>
#include <string.h>
/* The string "%2$d %1$d", with dollar characters protected from the shell's
   dollar expansion (possibly an autoconf bug).  */
static char format[] = { '%', '2', '$', 'd', ' ', '%', '1', '$', 'd', '\0' };
static char buf[100];
int main ()
{
  sprintf (buf, format, 33, 55);
  return (strcmp (buf, "55 33") != 0);
}
]])
  if(gt_cv_func_printf_posix)
    bash_define(HAVE_POSIX_PRINTF)
  endif()
endif()

# gt_FUNC_USELOCALE and gt_LOCALE_*: the locale systems lib/intl knows.
set(gt_working_uselocale no)
if(ac_cv_func_uselocale)
  bash_try(RUN gt_cv_func_uselocale_works [[
#include <locale.h>
#if HAVE_XLOCALE_H
# include <xlocale.h>
#endif
locale_t loc1;
int main ()
{
  uselocale (NULL);
  setlocale (LC_ALL, "en_US.UTF-8");
  return 0;
}
]])
  if(gt_cv_func_uselocale_works)
    set(gt_working_uselocale yes)
    bash_define(HAVE_WORKING_USELOCALE)
  endif()
endif()
set(gt_fake_locales no)
if(gt_working_uselocale)
  bash_try(RUN gt_cv_locale_fake [[
#include <locale.h>
#if HAVE_XLOCALE_H
# include <xlocale.h>
#endif
int main ()
{
  locale_t loc1, loc2;
  if (setlocale (LC_ALL, "de_DE.UTF-8") == NULL) return 1;
  if (setlocale (LC_ALL, "fr_FR.UTF-8") == NULL) return 1;
  loc1 = newlocale (LC_ALL_MASK, "de_DE.UTF-8", (locale_t)0);
  loc2 = newlocale (LC_ALL_MASK, "fr_FR.UTF-8", (locale_t)0);
  return !(loc1 == loc2);
}
]])
  if(gt_cv_locale_fake)
    set(gt_fake_locales yes)
    bash_define(HAVE_FAKE_LOCALES)
  endif()
  if(host_os MATCHES "^solaris")
    bash_program(_text "
                  #include <locale.h>
                  struct _LC_locale_t *x;
                  locale_t y;" "*y = x;")
    bash_try(COMPILE gt_cv_locale_solaris114 "${_text}")
    if(gt_cv_locale_solaris114)
      bash_define(HAVE_SOLARIS114_LOCALES)
    endif()
  endif()
  bash_func_links(getlocalename_l)
  if(ac_cv_func_getlocalename_l)
    bash_define(HAVE_GETLOCALENAME_L)
  endif()
endif()
if(host_os MATCHES "^aix")
  set(gt_nameless_locales yes)
  bash_define(HAVE_NAMELESS_LOCALES)
else()
  set(gt_nameless_locales no)
endif()
if(gt_working_uselocale AND NOT gt_fake_locales)
  bash_define(HAVE_GOOD_USELOCALE)
  if(gt_nameless_locales)
    bash_define(LOCALENAME_ENHANCE_LOCALE_FUNCS)
  endif()
endif()

# gt_INTL_MACOSX
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(_save "${BASH_CHECK_LIBS}")
  list(APPEND BASH_CHECK_LIBS "-Wl,-framework,CoreFoundation")
  bash_program(_text "#include <CoreFoundation/CFPreferences.h>" "CFPreferencesCopyAppValue(NULL, NULL)")
  bash_try(LINK gt_cv_func_CFPreferencesCopyAppValue "${_text}")
  bash_program(_text "#include <CoreFoundation/CFLocale.h>" "CFLocaleCopyPreferredLanguages();")
  bash_try(LINK gt_cv_func_CFLocaleCopyPreferredLanguages "${_text}")
  set(BASH_CHECK_LIBS "${_save}")
  if(gt_cv_func_CFPreferencesCopyAppValue)
    bash_define(HAVE_CFPREFERENCESCOPYAPPVALUE)
  endif()
  if(gt_cv_func_CFLocaleCopyPreferredLanguages)
    bash_define(HAVE_CFLOCALECOPYPREFERREDLANGUAGES)
  endif()
endif()

# AC_C_FLEXIBLE_ARRAY_MEMBER
bash_program(_text "#include <stdlib.h>
            #include <stdio.h>
            #include <stddef.h>
            struct m { struct m *next, **list; char name[]; };
            struct s { struct s *p; struct m *m; int n; double d[]; };" "int m = getchar ();
            size_t nbytes = offsetof (struct s, d) + m * sizeof (double);
            nbytes += sizeof (struct s) - 1;
            nbytes -= nbytes % sizeof (struct s);
            struct s *p = malloc (nbytes);
            p->p = p;
            p->m = NULL;
            p->d[0] = 0.0;
            return p->d != (double *) NULL;")
bash_try(COMPILE ac_cv_c_flexmember "${_text}")
if(ac_cv_c_flexmember)
  bash_define(FLEXIBLE_ARRAY_MEMBER "/**/")
else()
  bash_define(FLEXIBLE_ARRAY_MEMBER 1)
endif()

bash_check_type(ptrdiff_t long)
bash_check_headers(features.h stddef.h stdlib.h string.h)
bash_check_funcs(asprintf wprintf newlocale putenv setenv snprintf strnlen
  uselocale wcslen wcsnlen mbrtowc wcrtomb)
bash_check_decls(_snprintf _snwprintf INCLUDES "#include <stdio.h>\n")
bash_check_decls(getc_unlocked INCLUDES "#include <stdio.h>\n")

# AM_LANGINFO_CODESET
bash_program(_text "#include <langinfo.h>" "char* cs = nl_langinfo(CODESET); return !cs;")
bash_try(LINK am_cv_langinfo_codeset "${_text}")
if(am_cv_langinfo_codeset)
  bash_define(HAVE_NL_LANGINFO)
  bash_define(HAVE_LANGINFO_CODESET)
endif()

# gt_LC_MESSAGES
bash_program(_text "#include <locale.h>" "return LC_MESSAGES")
bash_try(LINK gt_cv_val_LC_MESSAGES "${_text}")
if(gt_cv_val_LC_MESSAGES)
  bash_define(HAVE_LC_MESSAGES)
endif()

# AM_GNU_GETTEXT: the C library's GNU gettext, an installed libintl, or the
# one in lib/intl.
set(USE_INCLUDED_LIBINTL OFF)
set(LIBINTL "")
if(USE_NLS)
  if(NOT BASH_INCLUDED_GETTEXT)
    # configure.ac asks for need-ngettext: gettext API version 2, which tests
    # ngettext and no revision.
    set(_gettext_main [[
int
main (void)
{

bindtextdomain ("", "");
return * gettext ("") + * ngettext ("", "", 0) + __GNU_GETTEXT_SYMBOL_EXPRESSION

  ;
  return 0;
}
]])
    bash_try(LINK gt_cv_func_gnugettext2_libc "#include <libintl.h>
#ifndef __GNU_GETTEXT_SUPPORTED_REVISION
extern int _nl_msg_cat_cntr;
extern int *_nl_domain_bindings;
#define __GNU_GETTEXT_SYMBOL_EXPRESSION (_nl_msg_cat_cntr + *_nl_domain_bindings)
#else
#define __GNU_GETTEXT_SYMBOL_EXPRESSION 0
#endif

${_gettext_main}")
    if(NOT gt_cv_func_gnugettext2_libc)
      find_library(BASH_INTL_LIBRARY intl)
      if(BASH_INTL_LIBRARY AND NOT DEFINED CACHE{gt_cv_func_gnugettext2_libintl})
        set(_libintl_test "#include <libintl.h>
#ifndef __GNU_GETTEXT_SUPPORTED_REVISION
extern int _nl_msg_cat_cntr;
extern
#ifdef __cplusplus
\"C\"
#endif
const char *_nl_expand_alias (const char *);
#define __GNU_GETTEXT_SYMBOL_EXPRESSION (_nl_msg_cat_cntr + *_nl_expand_alias (\"\"))
#else
#define __GNU_GETTEXT_SYMBOL_EXPRESSION 0
#endif

${_gettext_main}")
        # libintl alone, then libintl with libiconv.
        set(_save "${BASH_CHECK_LIBS}")
        list(APPEND BASH_CHECK_LIBS ${BASH_INTL_LIBRARY})
        bash_try(LINK _bash_libintl_alone "${_libintl_test}")
        set(_libintl_libs ${BASH_INTL_LIBRARY})
        if(NOT _bash_libintl_alone AND LIBICONV)
          list(APPEND BASH_CHECK_LIBS ${LIBICONV})
          bash_try(LINK _bash_libintl_with_iconv "${_libintl_test}")
          list(APPEND _libintl_libs ${LIBICONV})
        endif()
        set(BASH_CHECK_LIBS "${_save}")
        if(_bash_libintl_alone OR _bash_libintl_with_iconv)
          set(gt_cv_func_gnugettext2_libintl yes CACHE INTERNAL "")
          set(BASH_LIBINTL_LIBS "${_libintl_libs}" CACHE INTERNAL "")
        else()
          set(gt_cv_func_gnugettext2_libintl no CACHE INTERNAL "")
        endif()
      endif()
      if(gt_cv_func_gnugettext2_libintl)
        set(LIBINTL ${BASH_LIBINTL_LIBS})
      endif()
    endif()
  endif()
  if(BASH_INCLUDED_GETTEXT OR NOT (gt_cv_func_gnugettext2_libc OR gt_cv_func_gnugettext2_libintl))
    set(USE_INCLUDED_LIBINTL ON)
  endif()
  bash_define(ENABLE_NLS)
  if(NOT USE_INCLUDED_LIBINTL)
    bash_define(HAVE_GETTEXT)
    bash_define(HAVE_DCGETTEXT)
  endif()
endif()
