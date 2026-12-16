# What configure.ac decided, in configure.ac's order.
#
# Each section names the autoconf macro it replaces. The test programs are
# configure's own (see AutoconfChecks.cmake); the long ones live in
# cmake/checks/, copied verbatim from the generated configure script. Results
# land in CMake variables named like the config.h symbols, which
# configure_file() turns into config.h through config.h.cmake.

include(AutoconfChecks)

# --- the host description configure got from config.guess ------------------
#
# config.guess printed cpu-vendor-os; bash compiles it in (CONF_HOSTTYPE,
# CONF_OSTYPE, CONF_MACHTYPE, CONF_VENDOR) as $HOSTTYPE, $OSTYPE and
# $MACHTYPE. config.guess is gone; the same strings come from the compiler's
# target, with config.guess's spelling of them. BASH_HOST_TRIPLET overrides.
set(BASH_HOST_TRIPLET "" CACHE STRING
  "cpu-vendor-os as config.guess would print it (empty: derive it)")
if(BASH_HOST_TRIPLET)
  string(REGEX MATCH "^([^-]+)-([^-]+)-(.+)$" _ "${BASH_HOST_TRIPLET}")
  set(host_cpu "${CMAKE_MATCH_1}")
  set(host_vendor "${CMAKE_MATCH_2}")
  set(host_os "${CMAKE_MATCH_3}")
else()
  set(host_cpu "${CMAKE_SYSTEM_PROCESSOR}")
  string(TOLOWER "${CMAKE_SYSTEM_NAME}" host_os)
  set(host_vendor unknown)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # config.guess: x86 Linux is a "pc"; the C library names the ABI.
    if(host_cpu MATCHES "^(i.86|x86_64)$")
      set(host_vendor pc)
    endif()
    # config.guess's test: the C library names itself in its macros.
    set(_libc_test "${CMAKE_BINARY_DIR}/CMakeFiles/bash-libc.c")
    file(WRITE "${_libc_test}" [[#if defined(__ANDROID__)
LIBC=android
#else
#include <features.h>
#if defined(__UCLIBC__)
LIBC=uclibc
#elif defined(__dietlibc__)
LIBC=dietlibc
#elif defined(__GLIBC__)
LIBC=gnu
#elif defined(__LLVM_LIBC__)
LIBC=llvm
#else
#include <stdarg.h>
/* First heuristic to detect musl libc.  */
#ifdef __DEFINED_va_list
LIBC=musl
#endif
#endif
#endif
]])
    execute_process(COMMAND ${CMAKE_C_COMPILER} -E "${_libc_test}"
      OUTPUT_VARIABLE _out ERROR_QUIET)
    file(REMOVE "${_libc_test}")
    set(_libc gnu)   # config.guess: with no answer, pick glibc
    if(_out MATCHES "\nLIBC *= *([a-z]+)")
      set(_libc "${CMAKE_MATCH_1}")
    endif()
    # 32-bit ARM names its ABI after the libc: EABI, with or without the
    # hard-float calling convention.
    if(host_cpu MATCHES "^arm")
      file(WRITE "${_libc_test}" "__ARM_EABI__\n__ARM_PCS_VFP\n")
      execute_process(COMMAND ${CMAKE_C_COMPILER} -E "${_libc_test}"
        OUTPUT_VARIABLE _out ERROR_QUIET)
      file(REMOVE "${_libc_test}")
      if(NOT _out MATCHES "__ARM_EABI__")
        if(_out MATCHES "__ARM_PCS_VFP")
          string(APPEND _libc eabi)
        else()
          string(APPEND _libc eabihf)
        endif()
      endif()
    endif()
    set(host_os linux-${_libc})
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(host_vendor apple)
    set(host_os "darwin${CMAKE_SYSTEM_VERSION}")
  elseif(CMAKE_SYSTEM_NAME STREQUAL "SunOS")
    # SunOS 5.x is Solaris 2.x.
    string(REGEX REPLACE "^5" "solaris2" host_os "${CMAKE_SYSTEM_VERSION}")
    if(host_cpu MATCHES "^(sparc|sun4)")
      set(host_cpu sparc)
      set(host_vendor sun)
    else()
      set(host_vendor pc)
    endif()
  elseif(CMAKE_SYSTEM_NAME STREQUAL "HP-UX")
    # config.guess: sed 's/[^.]*.[0B]*//', the first match only.
    string(REGEX REPLACE "^[^.]*.[0B]*(.*)$" "\\1" _rev "${CMAKE_SYSTEM_VERSION}")
    set(host_os "hpux${_rev}")
    set(host_vendor hp)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "AIX")
    set(host_os "aix${CMAKE_SYSTEM_VERSION}")
    set(host_vendor ibm)
  elseif(CMAKE_SYSTEM_NAME MATCHES "^(CYGWIN|MSYS)")
    string(TOLOWER "${CMAKE_MATCH_1}" host_os)
    set(host_vendor pc)
  elseif(CMAKE_SYSTEM_NAME MATCHES "^(FreeBSD|NetBSD|OpenBSD|DragonFly)$")
    string(REGEX MATCH "^[0-9.]+" _version "${CMAKE_SYSTEM_VERSION}")
    set(host_os "${host_os}${_version}")
  endif()
endif()
set(host "${host_cpu}-${host_vendor}-${host_os}")

# --- feature options: configure.ac's AC_ARG_ENABLE list --------------------
#
# Same names and defaults as configure's --enable-* options; the minimal
# configuration (--enable-minimal-config) turns the defaults off.
option(BASH_MINIMAL_CONFIG "a minimal sh-like configuration" OFF)
if(BASH_MINIMAL_CONFIG)
  set(_on OFF)
else()
  set(_on ON)
endif()
option(BASH_ALIAS "enable shell aliases" ${_on})
option(BASH_ALT_ARRAY_IMPLEMENTATION "enable an alternate array implementation that optimizes speed at the cost of space" OFF)
option(BASH_ARITH_FOR_COMMAND "enable arithmetic for command" ${_on})
option(BASH_ARRAY_VARIABLES "include shell array variables" ${_on})
option(BASH_BANG_HISTORY "turn on csh-style history substitution" ${_on})
option(BASH_SOURCE_FULLPATH_DEFAULT_ON "enable the bash_source_fullpath option by default" OFF)
option(BASH_BRACE_EXPANSION "include brace expansion" ${_on})
option(BASH_CASEMOD_ATTRIBUTES "include case-modifying variable attributes" ${_on})
option(BASH_CASEMOD_EXPANSIONS "include case-modifying word expansions" ${_on})
option(BASH_COMMAND_TIMING "enable the time reserved word and command timing" ${_on})
option(BASH_COND_COMMAND "enable the conditional command" ${_on})
option(BASH_COND_REGEXP "enable extended regular expression matching in conditional commands" ${_on})
option(BASH_COPROCESSES "enable coprocess support and the coproc reserved word" ${_on})
option(BASH_DEBUGGER "enable support for bash debugger" ON)
option(BASH_DEV_FD_STAT_BROKEN "enable this option if stat on /dev/fd/N and fstat on file descriptor N don't return the same results" OFF)
option(BASH_DIREXPAND_DEFAULT "enable the direxpand shell option by default" OFF)
option(BASH_DIRECTORY_STACK "enable builtins pushd/popd/dirs" ${_on})
option(BASH_DISABLED_BUILTINS "allow disabled builtins to still be invoked" OFF)
option(BASH_DPAREN_ARITHMETIC "include ((...)) command" ${_on})
option(BASH_EXTENDED_GLOB "include ksh-style extended pattern matching" ${_on})
option(BASH_EXTENDED_GLOB_DEFAULT "force extended pattern matching to be enabled by default" OFF)
option(BASH_FUNCTION_IMPORT "allow bash to import exported function definitions by default" ON)
option(BASH_GLOB_ASCIIRANGES_DEFAULT "force bracket range expressions in pattern matching to use the C locale by default" ON)
option(BASH_HELP_BUILTIN "include the help builtin" ${_on})
option(BASH_HISTORY "turn on command history" ${_on})
option(BASH_JOB_CONTROL "enable job control features" ${_on})
option(BASH_MULTIBYTE "enable multibyte characters if OS supports them" ON)
option(BASH_NET_REDIRECTIONS "enable /dev/tcp/host/port redirection" ${_on})
option(BASH_PROCESS_SUBSTITUTION "enable process substitution" ${_on})
option(BASH_PROGCOMP "enable programmable completion and the complete builtin" ${_on})
option(BASH_PROMPT_STRING_DECODING "turn on escape character decoding in prompts" ${_on})
option(BASH_READLINE "turn on command line editing" ${_on})
option(BASH_RESTRICTED "enable a restricted shell" ${_on})
option(BASH_SELECT "include select command" ${_on})
option(BASH_SEPARATE_HELPFILES "use external files for help builtin documentation" OFF)
option(BASH_SINGLE_HELP_STRINGS "store help documentation as a single string to ease translation" ON)
option(BASH_STRICT_POSIX_DEFAULT "configure bash to be posix-conformant by default" OFF)
option(BASH_TRANSLATABLE_STRINGS "include support for $\"...\" translatable strings" ${_on})
option(BASH_XPG_ECHO_DEFAULT "make the echo builtin expand escape sequences by default" OFF)

# configure's GCC: any compiler that defines __GNUC__ (Clang does).
bash_egrep_cpp(_bash_not_gnuc "not_gnuc" "#ifndef __GNUC__\n not_gnuc\n#endif\n")
if(_bash_not_gnuc)
  set(BASH_GCC OFF)
else()
  set(BASH_GCC ON)
endif()

# Options that alter how bash is compiled and linked.
set(_memscramble ON)
if(host_os MATCHES "^sco3\\.2v[45]")
  set(_memscramble OFF)
endif()
option(BASH_MEM_SCRAMBLE "scramble memory on calls to malloc and free" ${_memscramble})
option(BASH_PROFILING "allow profiling with gprof" OFF)
# There is no static link: a statically linked bash cannot resolve the
# symbols of the builtins `enable -f` loads (no dynamic symbol table), and
# loading shared objects is not optional.

# Packages: --with-bash-malloc, --with-afs, --with-curses,
# --with-installed-readline, --with-included-gettext.
set(_bash_malloc ON)
foreach(_pattern "^alpha" "[Cc]ray" "-osf1" "-dgux" "^sparc-svr4" "^m68k-sysv$"
    "-bsdi2\\.1$" "-bsdi3\\.." "-opennt" "-interix" "-beos" "^sparc-linux" "-aix"
    "-cygwin" "^msys" "^aarch64-freebsd" "^riscv.*-freebsd" "-nextstep" "-openstep"
    "-macos" "-rhapsody" "-darwin" "-machten4$" "-qnx" "-nsk" "-haiku" "-genode"
    "^i370-")
  if("${host_cpu}-${host_os}" MATCHES "${_pattern}")
    set(_bash_malloc OFF)
  endif()
endforeach()
option(BASH_MALLOC "use the Bash version of malloc" ${_bash_malloc})
option(BASH_AFS "if you are running AFS" OFF)
option(BASH_CURSES "use the curses library instead of the termcap library" OFF)
option(BASH_INSTALLED_READLINE "use a version of the readline library that is already installed" OFF)
option(BASH_INCLUDED_GETTEXT "use the GNU gettext library included here (lib/intl)" OFF)

set(DEBUGGER_START_FILE "${CMAKE_INSTALL_FULL_DATADIR}/bashdb/bashdb-main.inc" CACHE STRING
  "location of bash debugger initialization file")

if(BASH_MALLOC)
  bash_define(USING_BASH_MALLOC)
endif()
if(BASH_AFS)
  bash_define(AFS)
endif()

foreach(_pair
    "BASH_ALIAS;ALIAS" "BASH_DIRECTORY_STACK;PUSHD_AND_POPD" "BASH_RESTRICTED;RESTRICTED_SHELL"
    "BASH_PROCESS_SUBSTITUTION;PROCESS_SUBSTITUTION" "BASH_PROMPT_STRING_DECODING;PROMPT_STRING_DECODE"
    "BASH_SELECT;SELECT_COMMAND" "BASH_HELP_BUILTIN;HELP_BUILTIN" "BASH_ARRAY_VARIABLES;ARRAY_VARS"
    "BASH_DPAREN_ARITHMETIC;DPAREN_ARITHMETIC" "BASH_BRACE_EXPANSION;BRACE_EXPANSION"
    "BASH_DISABLED_BUILTINS;DISABLED_BUILTINS" "BASH_COMMAND_TIMING;COMMAND_TIMING"
    "BASH_XPG_ECHO_DEFAULT;DEFAULT_ECHO_TO_XPG" "BASH_STRICT_POSIX_DEFAULT;STRICT_POSIX"
    "BASH_EXTENDED_GLOB;EXTENDED_GLOB")
  list(GET _pair 0 _option)
  list(GET _pair 1 _name)
  if(${_option})
    bash_define(${_name})
  endif()
endforeach()
if(BASH_EXTENDED_GLOB_DEFAULT)
  bash_define(EXTGLOB_DEFAULT 1)
else()
  bash_define(EXTGLOB_DEFAULT 0)
endif()
foreach(_pair
    "BASH_COND_COMMAND;COND_COMMAND" "BASH_COND_REGEXP;COND_REGEXP"
    "BASH_COPROCESSES;COPROCESS_SUPPORT" "BASH_ARITH_FOR_COMMAND;ARITH_FOR_COMMAND"
    "BASH_NET_REDIRECTIONS;NETWORK_REDIRECTIONS" "BASH_PROGCOMP;PROGRAMMABLE_COMPLETION")
  list(GET _pair 0 _option)
  list(GET _pair 1 _name)
  if(${_option})
    bash_define(${_name})
  endif()
endforeach()
if(NOT BASH_MULTIBYTE)
  bash_define(NO_MULTIBYTE_SUPPORT)
endif()
foreach(_pair
    "BASH_DEBUGGER;DEBUGGER" "BASH_CASEMOD_ATTRIBUTES;CASEMOD_ATTRS"
    "BASH_CASEMOD_EXPANSIONS;CASEMOD_EXPANSIONS" "BASH_DIREXPAND_DEFAULT;DIRCOMPLETE_EXPAND_DEFAULT")
  list(GET _pair 0 _option)
  list(GET _pair 1 _name)
  if(${_option})
    bash_define(${_name})
  endif()
endforeach()
if(BASH_GLOB_ASCIIRANGES_DEFAULT)
  bash_define(GLOBASCII_DEFAULT 1)
else()
  bash_define(GLOBASCII_DEFAULT 0)
endif()
if(BASH_FUNCTION_IMPORT)
  bash_define(FUNCTION_IMPORT)
endif()
if(BASH_DEV_FD_STAT_BROKEN)
  bash_define(DEV_FD_STAT_BROKEN)
endif()
if(BASH_ALT_ARRAY_IMPLEMENTATION)
  bash_define(ALT_ARRAY_IMPLEMENTATION)
endif()
if(BASH_TRANSLATABLE_STRINGS)
  bash_define(TRANSLATABLE_STRINGS)
endif()
if(BASH_SOURCE_FULLPATH_DEFAULT_ON)
  bash_define(BASH_SOURCE_FULLPATH_DEFAULT 1)
else()
  bash_define(BASH_SOURCE_FULLPATH_DEFAULT 0)
endif()
if(BASH_MEM_SCRAMBLE)
  bash_define(MEMSCRAMBLE)
endif()

# --- AC_USE_SYSTEM_EXTENSIONS ------------------------------------------------
#
# The headers configure checks first, with STDC_HEADERS defined; then the
# feature-test macros every later test is compiled under.
bash_define(STDC_HEADERS)
bash_check_headers(stdio.h stdlib.h string.h inttypes.h stdint.h strings.h
  sys/stat.h sys/types.h unistd.h wchar.h minix/config.h stdbool.h sys/param.h
  threads.h xlocale.h sys/time.h)
bash_program(_text "#         define __EXTENSIONS__ 1\n          ${BASH_INCLUDES_DEFAULT}" "")
bash_try(COMPILE ac_cv_safe_to_define___extensions__ "${_text}")
bash_program(_text "\n          #include <wchar.h>\n          mbstate_t x;" "")
bash_try(COMPILE _bash_mbstate_without_xopen "${_text}")
if(_bash_mbstate_without_xopen)
  set(ac_cv_should_define__xopen_source no)
else()
  bash_program(_text "\n            #define _XOPEN_SOURCE 500\n            #include <wchar.h>\n            mbstate_t x;" "")
  bash_try(COMPILE ac_cv_should_define__xopen_source "${_text}")
endif()
foreach(_name _ALL_SOURCE _DARWIN_C_SOURCE _GNU_SOURCE _HPUX_ALT_XOPEN_SOCKET_API
    _NETBSD_SOURCE _OPENBSD_SOURCE _POSIX_PTHREAD_SEMANTICS
    __STDC_WANT_IEC_60559_ATTRIBS_EXT__ __STDC_WANT_IEC_60559_BFP_EXT__
    __STDC_WANT_IEC_60559_DFP_EXT__ __STDC_WANT_IEC_60559_EXT__
    __STDC_WANT_IEC_60559_FUNCS_EXT__ __STDC_WANT_IEC_60559_TYPES_EXT__
    __STDC_WANT_LIB_EXT2__ __STDC_WANT_MATH_SPEC_FUNCS__ _TANDEM_SOURCE)
  bash_define(${_name})
endforeach()
if(HAVE_MINIX_CONFIG_H)
  bash_define(_MINIX)
  bash_define(_POSIX_SOURCE)
  bash_define(_POSIX_1_SOURCE 2)
endif()
if(ac_cv_safe_to_define___extensions__)
  bash_define(__EXTENSIONS__)
endif()
if(ac_cv_should_define__xopen_source)
  bash_define(_XOPEN_SOURCE 500)
endif()

# --- AC_SYS_LARGEFILE (with AC_SYS_YEAR2038, as autoconf 2.72 has it) -------
option(BASH_LARGEFILE "support large files where the system needs options for them" ON)
option(BASH_YEAR2038 "support timestamps after 2038 where the system needs options for them" OFF)
set(_largefile [[#include <sys/types.h>
#ifndef FTYPE
# define FTYPE off_t
#endif
 /* Check that FTYPE can represent 2**63 - 1 correctly.
    We can't simply define LARGE_FTYPE to be 9223372036854775807,
    since some C++ compilers masquerading as C compilers
    incorrectly reject 9223372036854775807.  */
#define LARGE_FTYPE (((FTYPE) 1 << 31 << 31) - 1 + ((FTYPE) 1 << 31 << 31))
  int FTYPE_is_large[(LARGE_FTYPE % 2147483629 == 721
		       && LARGE_FTYPE % 2147483647 == 1)
		      ? 1 : -1];]])
bash_program(_largefile "${_largefile}" "")
if(BASH_LARGEFILE OR BASH_YEAR2038)
  if(NOT DEFINED CACHE{ac_cv_sys_largefile_opts})
    set(_found "support not detected")
    foreach(_opt "none needed" -D_FILE_OFFSET_BITS=64 -D_LARGE_FILES=1 -n32)
      string(MAKE_C_IDENTIFIER "${_opt}" _id)
      if(_opt STREQUAL "none needed")
        set(BASH_TRY_FLAGS "")
      else()
        set(BASH_TRY_FLAGS ${_opt})
      endif()
      bash_try(COMPILE _bash_largefile_${_id} "${_largefile}")
      if(_bash_largefile_${_id})
        set(_found "${_opt}")
        if(_opt STREQUAL "none needed")
          # GNU/Linux s390x and alpha need _FILE_OFFSET_BITS=64 for wide ino_t.
          set(BASH_TRY_FLAGS -DFTYPE=ino_t)
          bash_try(COMPILE _bash_largefile_ino_t "${_largefile}")
          if(NOT _bash_largefile_ino_t)
            set(BASH_TRY_FLAGS -DFTYPE=ino_t -D_FILE_OFFSET_BITS=64)
            bash_try(COMPILE _bash_largefile_ino_t_64 "${_largefile}")
            if(_bash_largefile_ino_t_64)
              set(_found -D_FILE_OFFSET_BITS=64)
            endif()
          endif()
        endif()
        break()
      endif()
    endforeach()
    set(BASH_TRY_FLAGS "")
    set(ac_cv_sys_largefile_opts "${_found}" CACHE INTERNAL "")
  endif()
  if(ac_cv_sys_largefile_opts STREQUAL "-D_FILE_OFFSET_BITS=64")
    bash_define(_FILE_OFFSET_BITS 64)
  elseif(ac_cv_sys_largefile_opts STREQUAL "-D_LARGE_FILES=1")
    bash_define(_LARGE_FILES 1)
  elseif(ac_cv_sys_largefile_opts STREQUAL "-n32")
    # configure made it part of CC: every later test and compilation.
    string(APPEND CMAKE_C_FLAGS " -n32")
  endif()
  if(BASH_YEAR2038)
    if(NOT DEFINED CACHE{ac_cv_sys_year2038_opts})
      bash_program(_year2038 [[  #include <time.h>
  /* Check that time_t can represent 2**32 - 1 correctly.  */
  #define LARGE_TIME_T \
    ((time_t) (((time_t) 1 << 30) - 1 + 3 * ((time_t) 1 << 30)))
  int verify_time_t_range[(LARGE_TIME_T / 65537 == 65535
                           && LARGE_TIME_T % 65537 == 0)
                          ? 1 : -1];]] "")
      set(_found "support not detected")
      foreach(_opt "none needed" -D_TIME_BITS=64 -D__MINGW_USE_VC2005_COMPAT)
        string(MAKE_C_IDENTIFIER "${_opt}" _id)
        if(_opt STREQUAL "none needed")
          set(BASH_TRY_FLAGS "")
        else()
          set(BASH_TRY_FLAGS ${_opt})
        endif()
        bash_try(COMPILE _bash_year2038_${_id} "${_year2038}")
        if(_bash_year2038_${_id})
          set(_found "${_opt}")
          break()
        endif()
      endforeach()
      set(BASH_TRY_FLAGS "")
      set(ac_cv_sys_year2038_opts "${_found}" CACHE INTERNAL "")
    endif()
    if(ac_cv_sys_year2038_opts STREQUAL "-D_TIME_BITS=64")
      bash_define(_TIME_BITS 64)
    elseif(ac_cv_sys_year2038_opts STREQUAL "-D__MINGW_USE_VC2005_COMPAT")
      bash_define(__MINGW_USE_VC2005_COMPAT 1)
    endif()
  endif()
endif()

# --- the readline and history section ----------------------------------------
if(BASH_READLINE)
  bash_define(READLINE)
  # BASH_INSTALLED_READLINE: which version it is, RL_LIB_READLINE_VERSION
  # asks once the termcap library is known (BashSystemChecks.cmake).
endif()
if(BASH_HISTORY OR BASH_BANG_HISTORY)
  if(BASH_HISTORY)
    bash_define(HISTORY)
  endif()
  if(BASH_BANG_HISTORY)
    bash_define(BANG_HISTORY)
  endif()
endif()

# --- C compiler characteristics: AC_C_CONST ... gl_C_BOOL --------------------
bash_program(_text "" [[
#ifndef __cplusplus
  /* Ultrix mips cc rejects this sort of thing.  */
  typedef int charset[2];
  const charset cs = { 0, 0 };
  /* SunOS 4.1.1 cc rejects this.  */
  char const *const *pcpcc;
  char **ppc;
  /* NEC SVR4.0.2 mips cc rejects this.  */
  struct point {int x, y;};
  static struct point const zero = {0,0};
  /* IBM XL C 1.02.0.0 rejects this.
     It does not let you subtract one const X* pointer from another in
     an arm of an if-expression whose if-part is not a constant
     expression */
  const char *g = "string";
  pcpcc = &g + (g ? g-g : 0);
  /* HPUX 7.0 cc rejects these. */
  ++pcpcc;
  ppc = (char**) pcpcc;
  pcpcc = (char const *const *) ppc;
  { /* SCO 3.2v4 cc rejects this sort of thing.  */
    char tx;
    char *t = &tx;
    char const *s = 0 ? (char *) 0 : (char const *) 0;

    *t++ = 0;
    if (s) return 0;
  }
  { /* Someone thinks the Sun supposedly-ANSI compiler will reject this.  */
    int x[] = {25, 17};
    const int *foo = &x[0];
    ++foo;
  }
  { /* Sun SC1.0 ANSI compiler rejects this -- but not the above. */
    typedef const int *iptr;
    iptr p = 0;
    ++p;
  }
  { /* IBM XL C 1.02.0.0 rejects this sort of thing, saying
       "k.c", line 2.27: 1506-025 (S) Operand must be a modifiable lvalue. */
    struct s { int j; const int *ap[3]; } bx;
    struct s *b = &bx; b->j = 5;
  }
  { /* ULTRIX-32 V3.1 (Rev 9) vcc rejects this */
    const int foo = 10;
    if (!foo) return 0;
  }
  return !cs[0] && !zero.x;
#endif
]])
bash_try(COMPILE ac_cv_c_const "${_text}")
if(NOT ac_cv_c_const)
  bash_define(const "/**/")
endif()

# AC_C_INLINE: the first keyword that works; nothing to define for "inline".
if(NOT DEFINED CACHE{ac_cv_c_inline})
  set(_inline no)
  foreach(_kw inline __inline__ __inline)
    bash_try(COMPILE _bash_inline_${_kw} "#ifndef __cplusplus
typedef int foo_t;
static ${_kw} foo_t static_foo (void) {return 0; }
${_kw} foo_t foo (void) {return 0; }
#endif
")
    if(_bash_inline_${_kw})
      set(_inline ${_kw})
      break()
    endif()
  endforeach()
  set(ac_cv_c_inline ${_inline} CACHE INTERNAL "")
endif()
if(ac_cv_c_inline STREQUAL "no")
  bash_define(inline "")
elseif(NOT ac_cv_c_inline STREQUAL "inline")
  bash_define(inline ${ac_cv_c_inline})
endif()

# AC_C_BIGENDIAN: CMake knows the byte order; ac_cv_c_bigendian overrides.
if(NOT DEFINED CACHE{ac_cv_c_bigendian})
  if(CMAKE_C_BYTE_ORDER STREQUAL "BIG_ENDIAN")
    set(ac_cv_c_bigendian yes CACHE INTERNAL "")
  else()
    set(ac_cv_c_bigendian no CACHE INTERNAL "")
  endif()
endif()
if(ac_cv_c_bigendian STREQUAL "yes")
  bash_define(WORDS_BIGENDIAN)
endif()
# AC_C_STRINGIZE: defined for every standard C compiler, which CMake's C is.
bash_define(HAVE_STRINGIZE)

# AC_TYPE_LONG_DOUBLE
bash_program(_text "/* The Stardent Vistra knows sizeof (long double), but does
		 not support it.  */
	      long double foo = 0.0L;" "static int test_array [1 - 2 * !(/* On Ultrix 4.3 cc, long double is 4 and double is 8.  */
	      sizeof (double) <= sizeof (long double))];
test_array [0] = 0;
return test_array [0];
")
bash_try(COMPILE ac_cv_type_long_double "${_text}")
if(ac_cv_type_long_double)
  bash_define(HAVE_LONG_DOUBLE)
endif()

# AC_C_CHAR_UNSIGNED
bash_program(_text "${BASH_INCLUDES_DEFAULT}" "static int test_array [1 - 2 * !(((char) -1) < 0)];
test_array [0] = 0;
return test_array [0];
")
bash_try_value(COMPILE ac_cv_c_char_unsigned no yes "${_text}")
if(ac_cv_c_char_unsigned STREQUAL "yes")
  bash_define(__CHAR_UNSIGNED__)
endif()

# AC_C_VOLATILE
bash_program(_text "" "
volatile int x;
int * volatile y = (int *) 0;
return !x && !y;")
bash_try(COMPILE ac_cv_c_volatile "${_text}")
if(NOT ac_cv_c_volatile)
  bash_define(volatile "/**/")
endif()

# AC_C_RESTRICT: the first spelling that works, preferring the ones a C++
# compiler also accepts.
if(NOT DEFINED CACHE{ac_cv_c_restrict})
  set(_restrict no)
  foreach(_kw __restrict__ __restrict _Restrict restrict)
    bash_program(_text "typedef int *int_ptr;
	   int foo (int_ptr ${_kw} ip) { return ip[0]; }
	   int bar (int [${_kw}]); /* Catch GCC bug 14050.  */
	   int bar (int ip[${_kw}]) { return ip[0]; }
" "int s[1];
	   int *${_kw} t = s;
	   t[0] = 0;
	   return foo (t) + bar (t);
")
    bash_try(COMPILE _bash_restrict_${_kw} "${_text}")
    if(_bash_restrict_${_kw})
      set(_restrict ${_kw})
      break()
    endif()
  endforeach()
  set(ac_cv_c_restrict ${_restrict} CACHE INTERNAL "")
endif()
if(ac_cv_c_restrict STREQUAL "no")
  bash_define(restrict "/**/")
elseif(NOT ac_cv_c_restrict STREQUAL "restrict")
  bash_define(restrict "${ac_cv_c_restrict}")
endif()

# gl_C_BOOL
bash_program(_text "
          #if true == false
           #error \"true == false\"
          #endif
          extern bool b;
          bool b = true == false;" "")
bash_try(COMPILE gl_cv_c_bool "${_text}")
if(gl_cv_c_bool)
  bash_define(HAVE_C_BOOL)
endif()

# --- BASH_GNU_GETTEXT and the gnulib checks it pulls in ----------------------
include(BashGettextChecks)

# --- header files ------------------------------------------------------------

# AC_HEADER_DIRENT
foreach(_hdr dirent.h sys/ndir.h sys/dir.h ndir.h)
  string(MAKE_C_IDENTIFIER "${_hdr}" _id)
  string(TOUPPER "${_id}" _id)
  bash_program(_text "#include <sys/types.h>\n#include <${_hdr}>\n" "if ((DIR *) 0)\nreturn 0;")
  bash_try(COMPILE ac_cv_header_dirent_${_id} "${_text}")
  if(ac_cv_header_dirent_${_id})
    bash_define(HAVE_${_id})
    break()
  endif()
endforeach()
if(HAVE_DIRENT_H)
  set(_opendir_libs dir)
else()
  set(_opendir_libs x)
endif()
bash_check_lib_search(opendir ${_opendir_libs})

# AC_HEADER_MAJOR
bash_header_compiles(_found sys/mkdev.h "${BASH_INCLUDES_DEFAULT}")
if(_found)
  bash_define(MAJOR_IN_MKDEV)
else()
  bash_header_compiles(_found sys/sysmacros.h "${BASH_INCLUDES_DEFAULT}")
  if(_found)
    bash_define(MAJOR_IN_SYSMACROS)
  endif()
endif()

bash_check_headers(inttypes.h)
bash_check_headers(unistd.h stdlib.h varargs.h limits.h string.h
  memory.h locale.h termcap.h termio.h termios.h
  stddef.h stdint.h netdb.h pwd.h grp.h strings.h
  stdckdint.h
  regex.h syslog.h ulimit.h)
bash_check_headers(sys/pte.h sys/stream.h sys/select.h sys/file.h sys/ioctl.h
  sys/mman.h sys/param.h sys/random.h sys/socket.h sys/stat.h
  sys/time.h sys/times.h sys/types.h sys/wait.h)
bash_check_headers(netinet/in.h arpa/inet.h)
bash_check_headers(sys/ptem.h INCLUDES "
#if HAVE_SYS_STREAM_H
#  include <sys/stream.h>
#endif
")
bash_check_headers(sys/resource.h INCLUDES "
#if HAVE_SYS_TIME_H
#  include <sys/time.h>
#endif
")

# --- special checks for libc functions ---------------------------------------

# AC_FUNC_ALLOCA
bash_func_alloca()

# AC_FUNC_CHOWN
bash_check_type(uid_t int)
bash_check_type(gid_t int)
bash_check_source(_text func_chown_works.c)
bash_try(RUN ac_cv_func_chown_works "${_text}")
if(ac_cv_func_chown_works)
  bash_define(HAVE_CHOWN)
endif()

# AC_FUNC_GETPGRP
bash_program(_text "${BASH_INCLUDES_DEFAULT}" "getpgrp (0);")
bash_try_value(COMPILE ac_cv_func_getpgrp_void no yes "${_text}")
if(ac_cv_func_getpgrp_void STREQUAL "yes")
  bash_define(GETPGRP_VOID)
endif()

# AC_FUNC_VPRINTF
bash_check_funcs(vprintf)
if(NOT ac_cv_func_vprintf)
  bash_func_links(_doprnt)
  if(ac_cv_func__doprnt)
    bash_define(HAVE_DOPRNT)
  endif()
endif()

# AC_FUNC_STRCOLL
bash_program(_text "${BASH_INCLUDES_DEFAULT}" "return (strcoll (\"abc\", \"def\") >= 0 ||
	 strcoll (\"ABC\", \"DEF\") >= 0 ||
	 strcoll (\"123\", \"456\") >= 0)")
bash_try(RUN ac_cv_func_strcoll_works "${_text}")
if(ac_cv_func_strcoll_works)
  bash_define(HAVE_STRCOLL)
endif()

# If vprintf is not in libc, see if stdio.h declares it.
if(NOT ac_cv_func_vprintf)
  bash_egrep_cpp(_bash_vprintf_declared "int[ \t]*vprintf[^a-zA-Z0-9]" "#include <stdio.h>\n")
  if(_bash_vprintf_declared)
    set(ac_cv_func_vprintf yes)
    bash_define(HAVE_VPRINTF)
  endif()
endif()

# Version-specific system calls and libc functions.
bash_func_links(__setostype)
if(ac_cv_func___setostype)
  bash_define(HAVE_SETOSTYPE)
endif()
bash_func_links(wait3)
if(ac_cv_func_wait3)
  bash_define(HAVE_WAIT3)
endif()
bash_func_links(mkfifo)
if(ac_cv_func_mkfifo)
  bash_define(HAVE_MKFIFO)
else()
  bash_define(MKFIFO_MISSING)
endif()

# System calls.
bash_check_funcs(dup2 eaccess fcntl getdtablesize getentropy getgroups
  gethostname getpagesize getpeername getrandom getrlimit
  getrusage gettimeofday kill killpg lstat nanosleep
  pselect readlink
  select setdtablesize setitimer statfs
  tcgetpgrp uname ulimit waitpid)
bash_replace_funcs(rename)

# C library functions.
bash_check_funcs(bcopy bzero clock_gettime confstr faccessat fnmatch
  getaddrinfo gethostbyname getservbyname getservent inet_aton
  imaxdiv memmove pathconf putenv raise random regcomp regexec
  setenv setlinebuf setlocale setvbuf siginterrupt strchr
  sysconf syslog tcgetattr tcgetwinsize tcsetwinsize
  times ttyname tzset unsetenv)
bash_check_funcs(vasprintf asprintf)
bash_check_funcs(isascii isblank isgraph isprint isspace isxdigit)
bash_check_funcs(getpwent getpwnam getpwuid)
bash_check_funcs(mkstemp mkdtemp)
bash_check_funcs(arc4random)
bash_check_funcs(strlcat)
bash_check_funcs(memfd_create shm_open shm_mkstemp)
bash_replace_funcs(getcwd memset)
bash_replace_funcs(strcasecmp strcasestr strerror strftime strnlen strpbrk strstr)
bash_replace_funcs(strtod strtol strtoul strtoll strtoull strtoumax)
bash_replace_funcs(dprintf)
bash_replace_funcs(strdup)
bash_replace_funcs(strlcpy)
bash_replace_funcs(reallocarray)

bash_check_headers(libaudit.h)
bash_check_decls(AUDIT_USER_TTY INCLUDES "#include <linux/audit.h>\n")

bash_check_decls(confstr)
bash_check_decls(printf)
bash_check_decls(brk)
bash_check_decls(sbrk)
bash_check_decls(setregid)
bash_check_decls(strcpy)
bash_check_decls(strsignal)

bash_check_funcs(setresuid setresgid)

# The extra test for the horribly broken HP/UX 11.00 strtold(3).
bash_check_decls(strtold)
if(ac_cv_have_decl_strtold)
  bash_program(_text "#include <stdlib.h>" "long double r; char *foo, *bar; r = strtold(foo, &bar);")
  bash_try_value(COMPILE bash_cv_strtold_broken no yes "${_text}")
  if(bash_cv_strtold_broken STREQUAL "yes")
    bash_define(STRTOLD_BROKEN)
  endif()
endif()

bash_check_decls(strtol)
bash_check_decls(strtoll)
bash_check_decls(strtoul)
bash_check_decls(strtoull)
bash_check_decls(strtoumax)

# AC_FUNC_MKTIME
bash_check_funcs(alarm)
bash_check_source(_text func_working_mktime.c)
bash_try(RUN ac_cv_func_working_mktime "${_text}")
if(NOT ac_cv_func_working_mktime)
  list(APPEND BASH_LIBOBJS mktime)
endif()

# Checks for lib/intl and related code.
bash_check_headers(argz.h errno.h fcntl.h malloc.h stdio_ext.h)
bash_define(HAVE_MALLOC)
bash_func_mmap()
bash_check_funcs(__argz_count __argz_next __argz_stringify dcgettext
  locale_charset mempcpy
  munmap mremap stpcpy strcspn)
if(USE_INCLUDED_LIBINTL)
  bash_define(HAVE_LOCALE_CHARSET 1)
endif()

# --- BASH_CHECK_MULTIBYTE ------------------------------------------------------
bash_check_headers(wctype.h)
bash_check_headers(wchar.h)
bash_check_headers(langinfo.h)
bash_check_headers(mbstr.h)
bash_check_funcs(mbrlen mbscasecmp mbscmp mbsncmp mbsnrtowcs mbsrtowcs)
bash_replace_funcs(mbschr)
bash_check_funcs(wcrtomb wcscoll wcsdup wcwidth wctype wcsnrtombs)
bash_replace_funcs(wcswidth)
# AC_FUNC_MBRTOWC checks for both mbrtowc and mbstate_t.
bash_program(_text "#include <wchar.h>" "wchar_t wc;
	      char const s[] = \"\";
	      size_t n = 1;
	      mbstate_t state;
	      return ! (sizeof state && (mbrtowc) (&wc, s, n, &state));")
bash_try(LINK ac_cv_func_mbrtowc "${_text}")
if(ac_cv_func_mbrtowc)
  bash_define(HAVE_MBRTOWC)
  bash_define(HAVE_MBSTATE_T)
endif()
bash_check_funcs(iswlower iswupper towlower towupper iswctype)
# AM_LANGINFO_CODESET ran in the gettext section.
bash_program(_text "\n#include <wchar.h>" "
        wchar_t foo;
        foo = 0;
")
bash_try(COMPILE bash_cv_type_wchar_t "${_text}")
if(bash_cv_type_wchar_t)
  bash_define(HAVE_WCHAR_T 1)
endif()
bash_program(_text "\n#include <wctype.h>" "
        wctype_t foo;
        foo = 0;
")
bash_try(COMPILE bash_cv_type_wctype_t "${_text}")
if(bash_cv_type_wctype_t)
  bash_define(HAVE_WCTYPE_T 1)
endif()
bash_program(_text "\n#include <wctype.h>" "
        wint_t foo;
        foo = 0;
")
bash_try(COMPILE bash_cv_type_wint_t "${_text}")
if(bash_cv_type_wint_t)
  bash_define(HAVE_WINT_T 1)
endif()
bash_try(RUN bash_cv_wcwidth_broken [[
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>

#include <locale.h>
#include <wchar.h>

int
main(int c, char **v)
{
        int     w;

        setlocale(LC_ALL, "en_US.UTF-8");
        w = wcwidth (0x0301);
	if (w != 0)
	  exit (0);
	w = wcwidth (0x200b);
        exit (w == 0);  /* exit 0 if wcwidth broken */
}
]])
if(bash_cv_wcwidth_broken)
  bash_define(WCWIDTH_BROKEN 1)
endif()
if(am_cv_func_iconv STREQUAL "yes")
  set(_save "${BASH_CHECK_LIBS}")
  list(APPEND BASH_CHECK_LIBS ${LIBINTL} ${LIBICONV})
  bash_check_funcs(locale_charset)
  set(BASH_CHECK_LIBS "${_save}")
endif()
bash_check_sizeof(wchar_t SIZEOF_WCHAR_T)

# --- the dynamic loading library functions in libc and libdl ----------------
# enable -f loads builtins from shared objects on every system bash is built
# for: <dlfcn.h> and dlopen, dlsym, dlclose and dlerror are required, in libc
# or in libdl.
bash_header_compiles(_found dlfcn.h "${BASH_INCLUDES_DEFAULT}")
if(NOT _found)
  message(FATAL_ERROR "bash requires <dlfcn.h>: enable -f loads builtins from shared objects")
endif()
bash_check_lib(dl dlopen)
if(ac_cv_lib_dl_dlopen)
  bash_define(HAVE_LIBDL)
  list(PREPEND BASH_CHECK_LIBS dl)
  list(APPEND BASH_LIBS dl)
endif()
foreach(_func dlopen dlsym dlclose dlerror)
  bash_func_links(${_func})
  if(NOT ac_cv_func_${_func})
    message(FATAL_ERROR "bash requires ${_func} (in libc or libdl): enable -f loads builtins from shared objects")
  endif()
endforeach()

# Network functions: inet_aton again, this time with the headers.
if(NOT ac_cv_func_inet_aton)
  bash_program(_text "
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
struct in_addr ap;" " inet_aton(\"127.0.0.1\", &ap); ")
  bash_try(LINK bash_cv_func_inet_aton "${_text}")
  if(bash_cv_func_inet_aton)
    bash_define(HAVE_INET_ATON)
  else()
    list(APPEND BASH_LIBOBJS inet_aton)
  endif()
endif()

if(host_os MATCHES "^irix4")
  bash_check_lib(sun getpwent)
  if(ac_cv_lib_sun_getpwent)
    bash_define(HAVE_LIBSUN)
    list(PREPEND BASH_CHECK_LIBS sun)
    list(APPEND BASH_LIBS sun)
  endif()
endif()

# BASH_CHECK_LIB_SOCKET: getpeername in -lsocket, only if not in libc.
if(NOT ac_cv_func_getpeername)
  if(NOT DEFINED CACHE{bash_cv_have_socklib})
    bash_check_lib(socket getpeername nsl)
    set(bash_cv_have_socklib ${ac_cv_lib_socket_getpeername} CACHE INTERNAL "")
  endif()
  if(bash_cv_have_socklib)
    if(NOT DEFINED CACHE{bash_cv_have_libnsl})
      bash_check_lib(nsl t_open)
      set(bash_cv_have_libnsl ${ac_cv_lib_nsl_t_open} CACHE INTERNAL "")
    endif()
    if(bash_cv_have_libnsl)
      list(PREPEND BASH_CHECK_LIBS socket nsl)
      list(APPEND BASH_LIBS socket nsl)
    else()
      list(PREPEND BASH_CHECK_LIBS socket)
      list(APPEND BASH_LIBS socket)
    endif()
    bash_define(HAVE_LIBSOCKET)
    bash_define(HAVE_GETPEERNAME)
  endif()
endif()
# BASH_FUNC_GETHOSTBYNAME: in the socket libraries if not in libc.
if(NOT ac_cv_func_gethostbyname)
  bash_program(_text "\n#include <netdb.h>\n" "
struct hostent *hp;
hp = gethostbyname(\"localhost\");
")
  bash_try(LINK bash_cv_have_gethostbyname "${_text}")
  if(bash_cv_have_gethostbyname)
    bash_define(HAVE_GETHOSTBYNAME)
  endif()
endif()

# --- system types --------------------------------------------------------------

# AC_TYPE_GETGROUPS
if(NOT DEFINED CACHE{ac_cv_type_getgroups})
  bash_type_exists(ac_cv_type_gid_t gid_t "${BASH_INCLUDES_DEFAULT}")
  if(NOT ac_cv_type_gid_t)
    set(_getgroups int)
  else()
    # Strict type checking of extern declarations tells the array type.
    foreach(_type gid_t int float)
      if(_type STREQUAL "float")
        set(_decl "extern int getgroups(int, float);")
      else()
        set(_decl "extern int getgroups(int, ${_type} *);")
      endif()
      bash_program(_text "${BASH_INCLUDES_DEFAULT}\n${_decl}" "return !(getgroups(0, 0) >= 0);")
      bash_try(COMPILE _bash_getgroups_${_type} "${_text}")
    endforeach()
    if(_bash_getgroups_int AND NOT _bash_getgroups_gid_t)
      set(_getgroups int)
    elseif(_bash_getgroups_gid_t AND NOT _bash_getgroups_int)
      set(_getgroups gid_t)
    elseif(_bash_getgroups_gid_t AND _bash_getgroups_int)
      # Both compile: either getgroups has no prototype (int), or gid_t is a
      # typedef for int (gid_t). A blatantly wrong signature tells which.
      if(_bash_getgroups_float)
        set(_getgroups int)
      else()
        set(_getgroups gid_t)
      endif()
    else()
      set(_getgroups int)
    endif()
  endif()
  set(ac_cv_type_getgroups ${_getgroups} CACHE INTERNAL "")
endif()
bash_define(GETGROUPS_T ${ac_cv_type_getgroups})
bash_check_type(off_t "long int")
bash_check_type(mode_t int)
bash_check_type(uid_t int)
bash_check_type(gid_t int)
bash_type_exists(ac_cv_type_pid_t pid_t "${BASH_INCLUDES_DEFAULT}\n")
if(NOT ac_cv_type_pid_t)
  bash_program(_text "          #if defined _WIN64 && !defined __CYGWIN__\n          LLP64\n          #endif" "")
  bash_try(COMPILE _bash_not_llp64 "${_text}")
  if(_bash_not_llp64)
    bash_define(pid_t int)
  else()
    bash_define(pid_t __int64)
  endif()
endif()
bash_check_type(size_t "unsigned int")
bash_type_with_fallback(intptr_t HAVE_INTPTR_T "int;long int;long long int")
bash_type_with_fallback(uintptr_t HAVE_UINTPTR_T "unsigned int;unsigned long int;unsigned long long int")
bash_check_type(ssize_t int)
bash_check_type(time_t long)
bash_type_long_long_int()

# BASH_TYPE_SIG_ATOMIC_T
bash_program(_text " #include <signal.h> " " sig_atomic_t x; ")
bash_try(LINK ac_cv_have_sig_atomic_t "${_text}")
if(NOT ac_cv_have_sig_atomic_t)
  bash_check_type_egrep(sig_atomic_t "#include <signal.h>" int)
endif()

bash_check_sizeof(char SIZEOF_CHAR)
bash_check_sizeof(short SIZEOF_SHORT)
bash_check_sizeof(int SIZEOF_INT)
bash_check_sizeof(long SIZEOF_LONG)
bash_check_sizeof("char *" SIZEOF_CHAR_P)
bash_check_sizeof(size_t SIZEOF_SIZE_T)
bash_check_sizeof(double SIZEOF_DOUBLE)
bash_check_sizeof("long long" SIZEOF_LONG_LONG)

# BASH_TYPE_BITS16_T ... BASH_TYPE_BITS64_T
if(SIZEOF_SHORT EQUAL 2)
  bash_check_type(bits16_t short)
elseif(SIZEOF_CHAR EQUAL 2)
  bash_check_type(bits16_t char)
else()
  bash_check_type(bits16_t short)
endif()
if(SIZEOF_SHORT EQUAL 2)
  bash_check_type(u_bits16_t "unsigned short")
elseif(SIZEOF_CHAR EQUAL 2)
  bash_check_type(u_bits16_t "unsigned char")
else()
  bash_check_type(u_bits16_t "unsigned short")
endif()
if(SIZEOF_INT EQUAL 4)
  bash_check_type(bits32_t int)
elseif(SIZEOF_LONG EQUAL 4)
  bash_check_type(bits32_t long)
else()
  bash_check_type(bits32_t int)
endif()
if(SIZEOF_INT EQUAL 4)
  bash_check_type(u_bits32_t "unsigned int")
elseif(SIZEOF_LONG EQUAL 4)
  bash_check_type(u_bits32_t "unsigned long")
else()
  bash_check_type(u_bits32_t "unsigned int")
endif()
if(SIZEOF_CHAR_P EQUAL 8)
  bash_check_type(bits64_t "char *")
elseif(SIZEOF_DOUBLE EQUAL 8)
  bash_check_type(bits64_t double)
elseif(ac_cv_type_long_long AND SIZEOF_LONG_LONG EQUAL 8)
  bash_check_type(bits64_t "long long")
elseif(SIZEOF_LONG EQUAL 8)
  bash_check_type(bits64_t long)
else()
  bash_check_type(bits64_t double)
endif()

# BASH_TYPE_PTRDIFF_T
if(SIZEOF_INT EQUAL SIZEOF_CHAR_P)
  bash_check_type(ptrdiff_t int)
elseif(SIZEOF_LONG EQUAL SIZEOF_CHAR_P)
  bash_check_type(ptrdiff_t long)
elseif(ac_cv_type_long_long AND SIZEOF_LONG_LONG EQUAL SIZEOF_CHAR_P)
  bash_check_type(ptrdiff_t "long long")
else()
  bash_check_type(ptrdiff_t int)
endif()

# --- structures ----------------------------------------------------------------

# AC_HEADER_STAT
bash_program(_text [[#include <sys/types.h>
#include <sys/stat.h>

#if defined S_ISBLK && defined S_IFDIR
extern char c1[S_ISBLK (S_IFDIR) ? -1 : 1];
#endif

#if defined S_ISBLK && defined S_IFCHR
extern char c2[S_ISBLK (S_IFCHR) ? -1 : 1];
#endif

#if defined S_ISLNK && defined S_IFREG
extern char c3[S_ISLNK (S_IFREG) ? -1 : 1];
#endif

#if defined S_ISSOCK && defined S_IFREG
extern char c4[S_ISSOCK (S_IFREG) ? -1 : 1];
#endif
]] "")
bash_try_value(COMPILE ac_cv_header_stat_broken no yes "${_text}")
if(ac_cv_header_stat_broken STREQUAL "yes")
  bash_define(STAT_MACROS_BROKEN)
endif()

# AC_SYS_INTERPRETER: does the kernel run a #! script?
if(NOT DEFINED CACHE{ac_cv_sys_interpreter})
  set(_dir "${CMAKE_BINARY_DIR}/CMakeFiles/bash-interpreter")
  file(MAKE_DIRECTORY "${_dir}")
  file(WRITE "${_dir}/conftest" "#! /bin/cat\nexit 69\n")
  file(CHMOD "${_dir}/conftest" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
  execute_process(COMMAND "${_dir}/conftest" OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _rc)
  file(REMOVE_RECURSE "${_dir}")
  if(_rc STREQUAL "69")
    set(ac_cv_sys_interpreter no CACHE INTERNAL "")
  else()
    set(ac_cv_sys_interpreter yes CACHE INTERNAL "")
  endif()
endif()
if(ac_cv_sys_interpreter)
  bash_define(HAVE_HASH_BANG_EXEC)
endif()

# Miscellaneous bash tests.
if(NOT ac_cv_func_lstat)
  bash_program(_text "
		#include <sys/types.h>
		#include <sys/stat.h>
		" " lstat(\".\",(struct stat *)0); ")
  bash_try(LINK bash_cv_func_lstat "${_text}")
  if(bash_cv_func_lstat)
    bash_define(HAVE_LSTAT)
  endif()
endif()

# BASH_FUNC_STRCHRNUL
bash_program(_text "\n#include <string.h>\n" "const char *buf = \"abc\";
      return strchrnul (buf, 'd') != buf + 3;
")
bash_try(RUN bash_cv_func_strchrnul_works "${_text}")
if(NOT bash_cv_func_strchrnul_works)
  list(APPEND BASH_LIBOBJS strchrnul)
endif()

include(BashSystemChecks)
