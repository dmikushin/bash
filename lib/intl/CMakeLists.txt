# libintl: the GNU gettext runtime bash carries, built when the C library
# has no GNU gettext and no libintl is installed (or with
# BASH_INCLUDED_GETTEXT). plural.c is generated from plural.y upstream and
# shipped; it is used as it is.

# The values configure substituted into libgnuintl.in.h.
macro(_bash_intl_flag name condition)
  if(${condition})
    set(${name} 1)
  else()
    set(${name} 0)
  endif()
endmacro()
_bash_intl_flag(INTL_HAVE_POSIX_PRINTF gt_cv_func_printf_posix)
_bash_intl_flag(INTL_HAVE_ASPRINTF ac_cv_func_asprintf)
_bash_intl_flag(INTL_HAVE_SNPRINTF ac_cv_func_snprintf)
_bash_intl_flag(INTL_HAVE_NEWLOCALE ac_cv_func_newlocale)
_bash_intl_flag(INTL_HAVE_WPRINTF ac_cv_func_wprintf)
_bash_intl_flag(INTL_ENHANCE_LOCALE_FUNCS LOCALENAME_ENHANCE_LOCALE_FUNCS)

# libintl.h: libgnuintl.in.h without the IN_LIBGLOCALE lines.
file(READ libgnuintl.in.h _header)
string(REGEX REPLACE "[^\n]*IN_LIBGLOCALE[^\n]*\n" "" _header "${_header}")
foreach(_name HAVE_POSIX_PRINTF HAVE_ASPRINTF HAVE_SNPRINTF HAVE_WPRINTF
    HAVE_NEWLOCALE ENHANCE_LOCALE_FUNCS)
  string(REPLACE "@${_name}@" "${INTL_${_name}}" _header "${_header}")
endforeach()
file(CONFIGURE OUTPUT libintl.h CONTENT "${_header}" @ONLY)

# libgnuintl.h, which the library itself compiles against: the same, with
# every extern exported and export.h after the _LIBINTL_H guard.
file(READ export.h _export)
string(REGEX REPLACE "extern ([^\"])" "extern LIBINTL_DLL_EXPORTED \\1" _header "${_header}")
string(REGEX REPLACE "(#define _LIBINTL_H[^\n]*\n)" "\\1${_export}" _header "${_header}")
string(REPLACE "@HAVE_VISIBILITY@" "${HAVE_VISIBILITY}" _header "${_header}")
file(CONFIGURE OUTPUT libgnuintl.h CONTENT "${_header}" @ONLY)

# localename-table.h: every extern exported, export.h after the
# HAVE_WORKING_USELOCALE line.
file(READ localename-table.in.h _header)
string(REGEX REPLACE "extern ([^\"])" "extern LIBINTL_DLL_EXPORTED \\1" _header "${_header}")
string(REPLACE "extern," "extern LIBINTL_DLL_EXPORTED," _header "${_header}")
string(REGEX REPLACE "(#if HAVE_WORKING_USELOCALE[^\n]*\n)" "\\1${_export}" _header "${_header}")
string(REPLACE "@HAVE_VISIBILITY@" "${HAVE_VISIBILITY}" _header "${_header}")
file(CONFIGURE OUTPUT localename-table.h CONTENT "${_header}" @ONLY)

add_library(bash-intl STATIC
  bindtextdom.c dcgettext.c dgettext.c gettext.c
  finddomain.c hash-string.c loadmsgcat.c localealias.c
  textdomain.c l10nflist.c explodename.c dcigettext.c
  dcngettext.c dngettext.c ngettext.c plural.c plural-exp.c
  localcharset.c threadlib.c lock.c relocatable.c langprefs.c
  localename.c localename-table.c log.c printf.c setlocale.c
  setlocale-lock.c setlocale_null.c version.c xsize.c osdep.c
  intl-compat.c)
set_target_properties(bash-intl PROPERTIES OUTPUT_NAME intl)
target_compile_definitions(bash-intl PRIVATE
  LOCALEDIR="${BASH_LOCALEDIR}" LOCALE_ALIAS_PATH="${BASH_LOCALEDIR}"
  LIBDIR="${CMAKE_INSTALL_FULL_LIBDIR}" IN_LIBINTL BUILDING_LIBINTL SHELL)
# The top Makefile handed LOCAL_CFLAGS to this one as XCFLAGS.
target_compile_options(bash-intl PRIVATE ${LOCAL_CFLAGS})
target_include_directories(bash-intl PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}"
  "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}")

# The rest of bash finds libintl.h here (configure's INTL_INC).
set(BASH_INTL_INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}" PARENT_SCOPE)
