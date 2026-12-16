# The libc checks that came with configure's gettext section and that the
# shell itself still reads: uintmax_t and the AC_CHECK_FUNCS_ONCE list between
# the stdint and inttypes checks (gl_STDINT_H / gl_INTTYPES_H), iconv
# (lib/sh's \u conversion), localeconv and the uid functions, wchar_t/wint_t/
# intmax_t, nl_langinfo (CODESET).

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

bash_check_headers(inttypes.h unistd.h sys/param.h)
bash_check_funcs(getcwd getegid geteuid getgid getuid mempcpy munmap stpcpy
  strcasecmp tsearch __fsetlocking)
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

# AM_LANGINFO_CODESET
bash_program(_text "#include <langinfo.h>" "char* cs = nl_langinfo(CODESET); return !cs;")
bash_try(LINK am_cv_langinfo_codeset "${_text}")
if(am_cv_langinfo_codeset)
  bash_define(HAVE_NL_LANGINFO)
  bash_define(HAVE_LANGINFO_CODESET)
endif()
