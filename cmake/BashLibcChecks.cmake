# The libc checks that configure ran inside its gettext section and whose
# results the shell still reads: the AC_CHECK_FUNCS_ONCE list between
# gl_STDINT_H and gl_INTTYPES_H, iconv (lib/sh's \u conversion), a few libc
# functions and headers, wchar_t/wint_t and nl_langinfo (CODESET).

# The AC_CHECK_FUNCS_ONCE list that configure ran between gl_STDINT_H and
# gl_INTTYPES_H.
bash_func_alloca()
bash_check_funcs(vprintf alarm fpurge __fpurge snprintf vsnprintf)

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
bash_check_funcs(getcwd strcasecmp)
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
# AM_LANGINFO_CODESET
bash_program(_text "#include <langinfo.h>" "char* cs = nl_langinfo(CODESET); return !cs;")
bash_try(LINK am_cv_langinfo_codeset "${_text}")
if(am_cv_langinfo_codeset)
  bash_define(HAVE_NL_LANGINFO)
  bash_define(HAVE_LANGINFO_CODESET)
endif()
