# The checks configure.ac made, as CMake functions with autoconf's semantics.
#
# Every test program here is the one configure ran: the same source text
# (copied from configure.ac, aclocal.m4 and the generated configure script),
# preceded by every definition made so far, as autoconf's confdefs.h is. The
# confdefs part matters: later tests look at earlier results (HAVE_UNISTD_H,
# HAVE_POSIX_SIGNALS, _GNU_SOURCE ...), and a test without them answers a
# different question.
#
# Results are cached under autoconf's own cache variable names (ac_cv_*,
# bash_cv_*, gl_cv_*), so `cmake -D bash_cv_dev_fd=standard` overrides a check
# the way `bash_cv_dev_fd=standard ./configure` did.

include_guard(GLOBAL)

set(BASH_CONFDEFS "")
set(BASH_CHECK_LIBS "")
# configure compiled its tests with the CFLAGS the shell is compiled with:
# a build type's flags count (try_compile takes them from the configuration
# named here, policy CMP0066). The -O2 decides some answers: a reference to
# sys_errlist that -O2 removes links where glibc no longer exports it.
if(CMAKE_BUILD_TYPE)
  set(CMAKE_TRY_COMPILE_CONFIGURATION ${CMAKE_BUILD_TYPE})
endif()
# Linker options every linked test gets (configure's LDFLAGS: -static for a
# statically linked bash).
set(BASH_CHECK_LINK_OPTIONS "")

# The headers AC_INCLUDES_DEFAULT includes, guarded by what has been found.
set(BASH_INCLUDES_DEFAULT [[#include <stddef.h>
#ifdef HAVE_STDIO_H
# include <stdio.h>
#endif
#ifdef HAVE_STDLIB_H
# include <stdlib.h>
#endif
#ifdef HAVE_STRING_H
# include <string.h>
#endif
#ifdef HAVE_INTTYPES_H
# include <inttypes.h>
#endif
#ifdef HAVE_STDINT_H
# include <stdint.h>
#endif
#ifdef HAVE_STRINGS_H
# include <strings.h>
#endif
#ifdef HAVE_SYS_TYPES_H
# include <sys/types.h>
#endif
#ifdef HAVE_SYS_STAT_H
# include <sys/stat.h>
#endif
#ifdef HAVE_UNISTD_H
# include <unistd.h>
#endif]])

# AC_DEFINE / AC_DEFINE_UNQUOTED: set NAME (default value 1) for config.h and
# append it to the definitions later tests see.
macro(bash_define name)
  if(${ARGC} GREATER 1)
    set(${name} "${ARGV1}")
  else()
    set(${name} 1)
  endif()
  string(APPEND BASH_CONFDEFS "#define ${name} ${${name}}\n")
endmacro()

# AC_LANG_PROGRAM(PROLOGUE, BODY)
function(bash_program out prologue body)
  set(${out} "${prologue}\nint\nmain (void)\n{\n${body}\n  ;\n  return 0;\n}\n" PARENT_SCOPE)
endfunction()

function(_bash_source out text)
  set(${out} "/* confdefs.h */\n${BASH_CONFDEFS}/* end confdefs.h.  */\n${text}" PARENT_SCOPE)
endfunction()

# The directory a test program runs in: several create files there, as they
# did in configure's build directory.
function(_bash_run_directory out)
  set(dir "${CMAKE_BINARY_DIR}/CMakeFiles/bash-run")
  file(MAKE_DIRECTORY "${dir}")
  set(${out} "${dir}" PARENT_SCOPE)
endfunction()

# Compile (COMPILE), compile and link (LINK) or compile, link and run (RUN) a
# test program; cache yes/no in VAR. RUN succeeds when the program exits 0.
# BASH_TRY_FLAGS adds compiler flags, as a test that set CFLAGS did.
function(bash_try kind var text)
  if(DEFINED CACHE{${var}})
    return()
  endif()
  message(CHECK_START "${var}")
  _bash_source(source "${text}")
  if(kind STREQUAL "COMPILE")
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    try_compile(ok SOURCE_FROM_CONTENT conftest.c "${source}" NO_CACHE
      COMPILE_DEFINITIONS ${BASH_TRY_FLAGS} OUTPUT_VARIABLE log)
  elseif(kind STREQUAL "LINK")
    try_compile(ok SOURCE_FROM_CONTENT conftest.c "${source}" NO_CACHE
      COMPILE_DEFINITIONS ${BASH_TRY_FLAGS}
      LINK_OPTIONS ${BASH_CHECK_LINK_OPTIONS} LINK_LIBRARIES ${BASH_CHECK_LIBS} OUTPUT_VARIABLE log)
  elseif(kind STREQUAL "RUN")
    _bash_run_directory(dir)
    try_run(status ok SOURCE_FROM_CONTENT conftest.c "${source}" NO_CACHE
      COMPILE_DEFINITIONS ${BASH_TRY_FLAGS}
      LINK_OPTIONS ${BASH_CHECK_LINK_OPTIONS} LINK_LIBRARIES ${BASH_CHECK_LIBS}
      WORKING_DIRECTORY "${dir}"
      COMPILE_OUTPUT_VARIABLE log RUN_OUTPUT_VARIABLE run_log)
    if(ok AND NOT status EQUAL 0)
      set(ok FALSE)
    endif()
  else()
    message(FATAL_ERROR "bash_try: unknown kind ${kind}")
  endif()
  if(ok)
    set(${var} yes CACHE INTERNAL "")
    message(CHECK_PASS yes)
  else()
    set(${var} no CACHE INTERNAL "")
    message(CHECK_FAIL no)
  endif()
endfunction()

# bash_try, with configure's values for the result instead of yes/no: VAR is
# cached as YES_VALUE when the test succeeds, NO_VALUE when it fails, under
# configure's cache name, so `-DVAR=...` overrides the check as it did.
function(bash_try_value kind var yes_value no_value text)
  if(DEFINED CACHE{${var}})
    return()
  endif()
  bash_try(${kind} _bash_try_${var} "${text}")
  if(_bash_try_${var})
    set(${var} "${yes_value}" CACHE INTERNAL "")
  else()
    set(${var} "${no_value}" CACHE INTERNAL "")
  endif()
endfunction()

# Run a test program and cache its exit status in VAR (AC_RUN_IFELSE with
# `$?` as the result, as BASH_STRUCT_WEXITSTATUS_OFFSET and
# BASH_SIZEOF_RLIMIT use it).
function(bash_try_run_status var text)
  if(DEFINED CACHE{${var}})
    return()
  endif()
  _bash_source(source "${text}")
  _bash_run_directory(dir)
  try_run(status ok SOURCE_FROM_CONTENT conftest.c "${source}" NO_CACHE
    LINK_OPTIONS ${BASH_CHECK_LINK_OPTIONS} LINK_LIBRARIES ${BASH_CHECK_LIBS} WORKING_DIRECTORY "${dir}"
    COMPILE_OUTPUT_VARIABLE log)
  if(NOT ok)
    message(FATAL_ERROR "bash_try_run_status: ${var}: the test did not build:\n${log}")
  endif()
  set(${var} "${status}" CACHE INTERNAL "")
  message(STATUS "${var}: ${status}")
endfunction()

# AC_EGREP_CPP / AC_EGREP_HEADER: preprocess TEXT and look for REGEX.
function(bash_egrep_cpp var regex text)
  if(DEFINED CACHE{${var}})
    return()
  endif()
  _bash_source(source "${text}")
  # A neutral name: the preprocessor writes it into its output, where REGEX
  # would find it.
  set(file "${CMAKE_BINARY_DIR}/CMakeFiles/bash-egrep/conftest.c")
  file(WRITE "${file}" "${source}")
  string(TOUPPER "${CMAKE_BUILD_TYPE}" config)
  separate_arguments(flags NATIVE_COMMAND "${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_${config}}")
  execute_process(COMMAND ${CMAKE_C_COMPILER} ${flags} -E "${file}"
    OUTPUT_VARIABLE out ERROR_QUIET RESULT_VARIABLE rc)
  file(REMOVE "${file}")
  if(rc EQUAL 0 AND out MATCHES "${regex}")
    set(${var} yes CACHE INTERNAL "")
  else()
    set(${var} no CACHE INTERNAL "")
  endif()
  message(STATUS "${var}: ${${var}}")
endfunction()

# ac_fn_c_check_header_compile: does HEADER compile after INCLUDES? Caches
# ac_cv_header_<header>; sets RESULT to yes or no without defining anything.
function(bash_header_compiles result header includes)
  string(MAKE_C_IDENTIFIER "${header}" id)
  bash_try(COMPILE ac_cv_header_${id} "${includes}\n#include <${header}>\n")
  set(${result} ${ac_cv_header_${id}} PARENT_SCOPE)
endfunction()

# AC_CHECK_HEADERS(HEADER..., [INCLUDES]): HAVE_<HEADER> for each one found.
function(bash_check_headers)
  cmake_parse_arguments(arg "" "INCLUDES" "" ${ARGN})
  if(NOT DEFINED arg_INCLUDES)
    set(arg_INCLUDES "${BASH_INCLUDES_DEFAULT}")
  endif()
  foreach(header IN LISTS arg_UNPARSED_ARGUMENTS)
    bash_header_compiles(found "${header}" "${arg_INCLUDES}")
    if(found)
      string(MAKE_C_IDENTIFIER "${header}" id)
      string(TOUPPER "${id}" id)
      bash_define(HAVE_${id})
    endif()
  endforeach()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# The defines a function made, handed back to its caller.
macro(_bash_export_defines)
  string(REGEX MATCHALL "#define [A-Za-z_0-9]+" _bash_names "${BASH_CONFDEFS}")
  foreach(_bash_name IN LISTS _bash_names)
    string(REPLACE "#define " "" _bash_name "${_bash_name}")
    if(DEFINED ${_bash_name})
      set(${_bash_name} "${${_bash_name}}" PARENT_SCOPE)
    endif()
  endforeach()
endmacro()

# ac_fn_c_check_func: does FUNC link? Caches ac_cv_func_<func>, defines nothing.
function(bash_func_links func)
    bash_try(LINK ac_cv_func_${func} "\
/* Define ${func} to an innocuous variant, in case <limits.h> declares ${func}.
   For example, HP-UX 11i <limits.h> declares gettimeofday.  */
#define ${func} innocuous_${func}

/* System header to define __stub macros and hopefully few prototypes,
   which can conflict with char ${func} (void); below.  */

#include <limits.h>
#undef ${func}

/* Override any GCC internal prototype to avoid an error.
   Use char because int might match the return type of a GCC
   builtin and then its argument prototype would still apply.  */
#ifdef __cplusplus
extern \"C\"
#endif
char ${func} (void);
/* The GNU C library defines this for functions which it implements
    to always fail with ENOSYS.  Some functions are actually named
    something starting with __ and the normal name is an alias.  */
#if defined __stub_${func} || defined __stub___${func}
choke me
#endif

int
main (void)
{
return ${func} ();
  ;
  return 0;
}
")
endfunction()

# AC_CHECK_FUNCS(FUNC...): HAVE_<FUNC> for each one that links.
function(bash_check_funcs)
  foreach(func IN LISTS ARGN)
    bash_func_links(${func})
    if(ac_cv_func_${func})
      string(TOUPPER "${func}" id)
      bash_define(HAVE_${id})
    endif()
  endforeach()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# AC_REPLACE_FUNCS(FUNC...): AC_CHECK_FUNCS, and lib/sh/<func>.c joins
# BASH_LIBOBJS for each one missing.
function(bash_replace_funcs)
  bash_check_funcs(${ARGN})
  foreach(func IN LISTS ARGN)
    if(NOT ac_cv_func_${func})
      list(APPEND BASH_LIBOBJS ${func})
    endif()
  endforeach()
  set(BASH_LIBOBJS "${BASH_LIBOBJS}" PARENT_SCOPE)
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# AC_CHECK_DECLS(SYMBOL..., [INCLUDES]): HAVE_DECL_<SYMBOL> is always defined,
# to 1 or 0.
function(bash_check_decls)
  cmake_parse_arguments(arg "" "INCLUDES" "" ${ARGN})
  if(NOT DEFINED arg_INCLUDES)
    set(arg_INCLUDES "${BASH_INCLUDES_DEFAULT}")
  endif()
  foreach(symbol IN LISTS arg_UNPARSED_ARGUMENTS)
    string(TOUPPER "${symbol}" id)
    bash_program(text "${arg_INCLUDES}" "#ifndef ${symbol}
#ifdef __cplusplus
  (void) ${symbol};
#else
  (void) ${symbol};
#endif
#endif
")
    bash_try(COMPILE ac_cv_have_decl_${symbol} "${text}")
    if(ac_cv_have_decl_${symbol})
      bash_define(HAVE_DECL_${id} 1)
    else()
      bash_define(HAVE_DECL_${id} 0)
    endif()
  endforeach()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# The two-step type test of AC_CHECK_TYPE: the type exists if sizeof(TYPE)
# compiles and sizeof((TYPE)) does not (which rules out an object named TYPE).
function(bash_type_exists var type includes)
  if(DEFINED CACHE{${var}})
    return()
  endif()
  bash_program(first "${includes}" "if (sizeof (${type}))\n\t return 0;")
  bash_try(COMPILE ${var}_sizeof "${first}")
  if(${var}_sizeof)
    bash_program(second "${includes}" "if (sizeof ((${type})))\n\t    return 0;")
    bash_try(COMPILE ${var}_paren "${second}")
    if(${var}_paren)
      set(${var} no CACHE INTERNAL "")
    else()
      set(${var} yes CACHE INTERNAL "")
    endif()
  else()
    set(${var} no CACHE INTERNAL "")
  endif()
endfunction()

# AC_CHECK_TYPE(TYPE, DEFAULT): #define TYPE DEFAULT when the system lacks it.
function(bash_check_type type default)
  cmake_parse_arguments(arg "" "INCLUDES" "" ${ARGN})
  if(NOT DEFINED arg_INCLUDES)
    set(arg_INCLUDES "${BASH_INCLUDES_DEFAULT}")
  endif()
  string(MAKE_C_IDENTIFIER "${type}" id)
  bash_type_exists(ac_cv_type_${id} "${type}" "${arg_INCLUDES}")
  if(NOT ac_cv_type_${id})
    bash_define(${type} "${default}")
  endif()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# AC_CHECK_MEMBERS(AGGREGATE.MEMBER, [INCLUDES]): HAVE_<AGGREGATE>_<MEMBER>.
function(bash_check_member aggregate member)
  cmake_parse_arguments(arg "" "INCLUDES;DEFINE" "" ${ARGN})
  if(NOT DEFINED arg_INCLUDES)
    set(arg_INCLUDES "${BASH_INCLUDES_DEFAULT}")
  endif()
  string(MAKE_C_IDENTIFIER "${aggregate}_${member}" id)
  string(TOUPPER "${id}" ID)
  set(var ac_cv_member_${id})
  if(NOT DEFINED CACHE{${var}})
    bash_program(first "${arg_INCLUDES}" "static ${aggregate} ac_aggr;\nif (ac_aggr.${member})\nreturn 0;")
    bash_try(COMPILE ${var}_value "${first}")
    if(${var}_value)
      set(${var} yes CACHE INTERNAL "")
    else()
      bash_program(second "${arg_INCLUDES}" "static ${aggregate} ac_aggr;\nif (sizeof ac_aggr.${member})\nreturn 0;")
      bash_try(COMPILE ${var}_sizeof "${second}")
      set(${var} ${${var}_sizeof} CACHE INTERNAL "")
    endif()
  endif()
  if(${var})
    if(DEFINED arg_DEFINE)
      bash_define(${arg_DEFINE})
    else()
      bash_define(HAVE_${ID})
    endif()
  endif()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# AC_CHECK_LIB(LIBRARY, FUNCTION): is FUNCTION in -lLIBRARY? Caches
# ac_cv_lib_<LIBRARY>_<FUNCTION>.
function(bash_check_lib library func)
  string(MAKE_C_IDENTIFIER "${library}" id)
  set(var ac_cv_lib_${id}_${func})
  if(DEFINED CACHE{${var}})
    return()
  endif()
  _bash_source(source "\
/* Override any GCC internal prototype to avoid an error.
   Use char because int might match the return type of a GCC
   builtin and then its argument prototype would still apply.  */
char ${func} (void);
int
main (void)
{
return ${func} ();
  ;
  return 0;
}
")
  try_compile(ok SOURCE_FROM_CONTENT conftest.c "${source}" NO_CACHE
    LINK_OPTIONS ${BASH_CHECK_LINK_OPTIONS} LINK_LIBRARIES ${library} ${ARGN} ${BASH_CHECK_LIBS})
  if(ok)
    set(${var} yes CACHE INTERNAL "")
  else()
    set(${var} no CACHE INTERNAL "")
  endif()
endfunction()

# The config.h line for a name configure may define to an empty value or not
# at all, which #cmakedefine cannot express.
function(bash_config_line name)
  if(DEFINED ${name})
    set(BASH_CONFIG_LINE_${name} "#define ${name} ${${name}}" PARENT_SCOPE)
  else()
    set(BASH_CONFIG_LINE_${name} "/* #undef ${name} */" PARENT_SCOPE)
  endif()
endfunction()

# AC_SEARCH_LIBS(FUNC, LIBRARY...): libc first, then each library; the one
# that provides FUNC joins the libraries of later tests and of bash.
function(bash_check_lib_search func)
  set(var ac_cv_search_${func})
  if(NOT DEFINED CACHE{${var}})
    bash_func_links(${func})
    if(ac_cv_func_${func})
      set(${var} "none required" CACHE INTERNAL "")
    else()
      set(${var} no CACHE INTERNAL "")
      foreach(library IN LISTS ARGN)
        bash_check_lib(${library} ${func})
        string(MAKE_C_IDENTIFIER "${library}" id)
        if(ac_cv_lib_${id}_${func})
          set(${var} "${library}" CACHE INTERNAL "")
          break()
        endif()
      endforeach()
    endif()
  endif()
  if(NOT ${var} STREQUAL "none required" AND ${var})
    list(PREPEND BASH_CHECK_LIBS ${${var}})
    list(APPEND BASH_LIBS ${${var}})
    set(BASH_CHECK_LIBS "${BASH_CHECK_LIBS}" PARENT_SCOPE)
    set(BASH_LIBS "${BASH_LIBS}" PARENT_SCOPE)
  endif()
endfunction()

# AC_CHECK_SIZEOF(TYPE): VAR is sizeof(TYPE), 0 when there is no such type.
function(bash_check_sizeof type var)
  include(CheckTypeSize)
  set(CMAKE_REQUIRED_QUIET ON)
  check_type_size("${type}" ${var} LANGUAGE C)
  if(NOT HAVE_${var})
    set(${var} 0)
  endif()
  bash_define(${var} ${${var}})
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  set(${var} "${${var}}" PARENT_SCOPE)
endfunction()

# AC_TYPE_INTPTR_T / AC_TYPE_UINTPTR_T: HAVE_TYPE when the type exists,
# otherwise #define TYPE as the first candidate wide enough for a pointer.
function(bash_type_with_fallback type have candidates)
  bash_type_exists(ac_cv_type_${type} "${type}" "${BASH_INCLUDES_DEFAULT}")
  if(ac_cv_type_${type})
    bash_define(${have})
  else()
    foreach(candidate IN LISTS candidates)
      string(MAKE_C_IDENTIFIER "${candidate}" id)
      bash_program(text "${BASH_INCLUDES_DEFAULT}" "static int test_array [1 - 2 * !(sizeof (void *) <= sizeof (${candidate}))];
test_array [0] = 0;
return test_array [0];
")
      bash_try(COMPILE _bash_${type}_as_${id} "${text}")
      if(_bash_${type}_as_${id})
        bash_define(${type} "${candidate}")
        break()
      endif()
    endforeach()
  endif()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# BASH_CHECK_TYPE(TYPE, HEADERS, DEFAULT, [VALUE-IF-FOUND]): is TYPE in the
# preprocessed headers? #define TYPE DEFAULT if not.
function(bash_check_type_egrep type headers default)
  bash_egrep_cpp(bash_cv_type_${type} "${type}" "#include <sys/types.h>
#if HAVE_STDLIB_H
#include <stdlib.h>
#endif
#if HAVE_STDDEF_H
#include <stddef.h>
#endif
#if HAVE_INTTYPES_H
#include <inttypes.h>
#endif
#if HAVE_STDINT_H
#include <stdint.h>
#endif
${headers}
")
  if(bash_cv_type_${type} AND ARGC GREATER 3)
    bash_define(${ARGV3})
  endif()
  if(NOT bash_cv_type_${type})
    bash_define(${type} "${default}")
  endif()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# The functions below read their long test programs from cmake/checks/, where
# they are kept as configure had them; @BASH_INCLUDES_DEFAULT@ stands for
# AC_INCLUDES_DEFAULT.
set(BASH_CHECKS_DIR "${CMAKE_CURRENT_LIST_DIR}/checks")
function(bash_check_source out name)
  file(READ "${BASH_CHECKS_DIR}/${name}" text)
  string(REPLACE "@BASH_INCLUDES_DEFAULT@" "${BASH_INCLUDES_DEFAULT}" text "${text}")
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# AC_FUNC_ALLOCA: HAVE_ALLOCA_H and HAVE_ALLOCA, or the C alloca
# (C_ALLOCA, STACK_DIRECTION) when the compiler has none.
function(bash_func_alloca)
  bash_program(text "#include <alloca.h>" "char *p = (char *) alloca (2 * sizeof (int));
			  if (p) return 0;")
  bash_try(LINK ac_cv_working_alloca_h "${text}")
  if(ac_cv_working_alloca_h)
    bash_define(HAVE_ALLOCA_H)
  endif()
  bash_program(text "#include <stdlib.h>
#include <stddef.h>
#ifndef alloca
# ifdef __GNUC__
#  define alloca __builtin_alloca
# elif defined _MSC_VER
#  include <malloc.h>
#  define alloca _alloca
# else
#  ifdef  __cplusplus
extern \"C\"
#  endif
void *alloca (size_t);
# endif
#endif
" "char *p = (char *) alloca (1);
				    if (p) return 0;")
  bash_try(LINK ac_cv_func_alloca_works "${text}")
  if(ac_cv_func_alloca_works)
    bash_define(HAVE_ALLOCA)
  else()
    bash_define(C_ALLOCA)
    bash_check_source(text c_stack_direction.c)
    bash_try(RUN _bash_stack_grows_down "${text}")
    if(_bash_stack_grows_down)
      bash_define(STACK_DIRECTION -1)
    else()
      bash_define(STACK_DIRECTION 1)
    endif()
  endif()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# AC_FUNC_MMAP: HAVE_MMAP when private fixed mappings behave.
function(bash_func_mmap)
  bash_check_funcs(getpagesize)
  bash_check_source(text func_mmap_fixed_mapped.c)
  bash_try(RUN ac_cv_func_mmap_fixed_mapped "${text}")
  if(ac_cv_func_mmap_fixed_mapped)
    bash_define(HAVE_MMAP)
  endif()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()

# AC_TYPE_UNSIGNED_LONG_LONG_INT and AC_TYPE_LONG_LONG_INT.
function(bash_type_long_long_int)
  bash_program(text "  /* For now, do not test the preprocessor; as of 2007 there are too many
	 implementations with broken preprocessors.  Perhaps this can
	 be revisited in 2012.  In the meantime, code should not expect
	 #if to work with literals wider than 32 bits.  */
      /* Test literals.  */
      long long int ll = 9223372036854775807ll;
      long long int nll = -9223372036854775807LL;
      unsigned long long int ull = 18446744073709551615ULL;
      /* Test constant expressions.   */
      typedef int a[((-9223372036854775807LL < 0 && 0 < 9223372036854775807ll)
		     ? 1 : -1)];
      typedef int b[(18446744073709551615ULL <= (unsigned long long int) -1
		     ? 1 : -1)];
      int i = 63;" "/* Test availability of runtime routines for shift and division.  */
      long long int llmax = 9223372036854775807ll;
      unsigned long long int ullmax = 18446744073709551615ull;
      return ((ll << 63) | (ll >> 63) | (ll < i) | (ll > i)
	      | (llmax / ll) | (llmax % ll)
	      | (ull << 63) | (ull >> 63) | (ull << i) | (ull >> i)
	      | (ullmax / ull) | (ullmax % ull));")
  bash_try(LINK ac_cv_type_unsigned_long_long_int "${text}")
  if(ac_cv_type_unsigned_long_long_int)
    bash_define(HAVE_UNSIGNED_LONG_LONG_INT)
    bash_program(text "#include <limits.h>
		   #ifndef LLONG_MAX
		   # define HALF \\
			    (1LL << (sizeof (long long int) * CHAR_BIT - 2))
		   # define LLONG_MAX (HALF - 1 + HALF)
		   #endif" "long long int n = 1;
		   int i;
		   for (i = 0; ; i++)
		     {
		       long long int m = n << i;
		       if (m >> i != n)
			 return 1;
		       if (LLONG_MAX / 2 < m)
			 break;
		     }
		   return 0;")
    bash_try(RUN ac_cv_type_long_long_int "${text}")
    if(ac_cv_type_long_long_int)
      bash_define(HAVE_LONG_LONG_INT)
    endif()
  else()
    set(ac_cv_type_long_long_int no CACHE INTERNAL "")
  endif()
  set(BASH_CONFDEFS "${BASH_CONFDEFS}" PARENT_SCOPE)
  _bash_export_defines()
endfunction()
