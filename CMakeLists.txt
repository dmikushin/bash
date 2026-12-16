# GNU Bash, built with CMake.
#
# This replaces the autoconf/make build: configure.ac's checks are in
# cmake/BashConfigure.cmake (with the test programs configure ran), the
# templates configure substituted are configured with configure_file(), and
# each directory's Makefile.in became its CMakeLists.txt. The options keep
# configure's names: --enable-foo-bar is BASH_FOO_BAR, --with-bash-malloc is
# BASH_MALLOC, --with-installed-readline is BASH_INSTALLED_READLINE.
cmake_minimum_required(VERSION 3.25)

# configure's CFLAGS when none were given: "-g -O2", and with GCC the style
# flags below. A build type or CMAKE_C_FLAGS from the user replace them.
if(NOT DEFINED CMAKE_C_FLAGS AND NOT DEFINED ENV{CFLAGS} AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_C_FLAGS_INIT "-g -O2")
  set(BASH_AUTO_CFLAGS ON)
endif()

project(bash VERSION 5.3 DESCRIPTION "GNU Bourne Again SHell" LANGUAGES C)

if(CMAKE_CROSSCOMPILING)
  message(FATAL_ERROR "bash builds and runs host tools (mksignames, mksyntax, mkbuiltins, "
    "psize.aux) while it builds; cross-compiling them needs a native toolchain, "
    "which this build does not provide. Build natively.")
endif()

set(BASHVERS ${PROJECT_VERSION})
set(RELSTATUS release)
set(PACKAGE_NAME bash)
set(PACKAGE_TARNAME bash)
set(PACKAGE_VERSION "${BASHVERS}-${RELSTATUS}")
set(PACKAGE_STRING "${PACKAGE_NAME} ${PACKAGE_VERSION}")
set(PACKAGE_BUGREPORT bug-bash@gnu.org)
set(PACKAGE_URL "")   # AC_INIT named none

# Debugging code is compiled in for alpha, beta, devel and rc releases.
set(DEBUG "")
set(MALLOC_DEBUG "")
if(RELSTATUS MATCHES "^(alp|bet|dev|rc|releng|maint)")
  set(DEBUG -DDEBUG)
  set(MALLOC_DEBUG -DMALLOC_DEBUG)
endif()

include(GNUInstallDirs)
list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(BashConfigure)

# --- generated headers -------------------------------------------------------

# Lines configure writes for names that may be empty or 0; and the three
# #define lines of config.h.cmake configure leaves alone when it defines
# nothing for them.
file(STRINGS config.h.cmake _lines REGEX "^@BASH_CONFIG_LINE_[A-Za-z_0-9]+@$")
foreach(_line IN LISTS _lines)
  string(REGEX REPLACE "^@BASH_CONFIG_LINE_(.*)@$" "\\1" _name "${_line}")
  bash_config_line(${_name})
endforeach()
foreach(_name COND_REGEXP COPROCESS_SUPPORT)
  if(NOT DEFINED ${_name})
    set(BASH_CONFIG_LINE_${_name} "#define ${_name}")
  endif()
endforeach()
bash_config_line(HAVE_RENAME)
if(NOT DEFINED HAVE_RENAME)
  set(BASH_CONFIG_LINE_HAVE_RENAME "#define HAVE_RENAME")
endif()
configure_file(config.h.cmake config.h @ONLY)
configure_file(buildconf.h.cmake buildconf.h @ONLY)
configure_file(pathnames.h.in pathnames.h @ONLY)

# version.h, as support/mkversion.sh wrote it. BUILDVERSION is the "(1)" in
# $BASH_VERSION; mkversion counted rebuilds in .build, which made the version
# string depend on how often a tree had been built. Here it is fixed.
set(BASH_BUILDVERSION 1 CACHE STRING "the build number in $BASH_VERSION")
file(STRINGS patchlevel.h _patchlevel REGEX "^#define[ \t]+PATCHLEVEL[ \t]")
string(REGEX MATCH "[0-9]+$" PATCHLEVEL "${_patchlevel}")
string(REGEX MATCH "^[0-9]+" DIST_MAJOR "${BASHVERS}")
string(REGEX MATCH "[0-9]+$" DIST_MINOR "${BASHVERS}")
configure_file(version.h.in version.h @ONLY)

# stdckdint.h, from include/ when the C library has none.
if(NOT HAVE_STDCKDINT_H)
  configure_file(include/stdckdint.in.h stdckdint.h COPYONLY)
endif()

# --- compiler flags all of bash shares ----------------------------------------

# configure's STYLE_CFLAGS: with GCC and the default CFLAGS, silence the two
# warnings bash's style triggers everywhere.
set(STYLE_CFLAGS "")
if(BASH_AUTO_CFLAGS AND BASH_GCC)
  set(STYLE_CFLAGS -Wno-parentheses -Wno-format-security)
endif()
# configure's PROFILE_FLAGS: compiled into the shell and the libraries whose
# Makefiles named it (not readline, termcap, intl, the loadables or the
# top-level build tools), and linked into bash.
set(BASH_PROFILE_FLAGS "")
if(BASH_PROFILING)
  set(BASH_PROFILE_FLAGS -pg)
  set(DEBUG "")
  set(MALLOC_DEBUG "")
endif()
# The Makefile's STATIC_LD: -static on every link with GCC.
if(BASH_STATIC_LINK AND BASH_GCC)
  add_link_options(-static)
endif()

# Every compilation sees config.h; the compile definitions configure passed
# on every command line.
set(BASH_LOCALEDIR "${CMAKE_INSTALL_FULL_LOCALEDIR}")
add_compile_definitions(HAVE_CONFIG_H)

# The definitions the top-level Makefile gave its own objects (SYSTEM_FLAGS
# and LOCALE_DEFS) and its include path.
set(BASH_SYSTEM_DEFINITIONS
  PROGRAM="bash" CONF_HOSTTYPE="${host_cpu}" CONF_OSTYPE="${host_os}"
  CONF_MACHTYPE="${host}" CONF_VENDOR="${host_vendor}"
  LOCALEDIR="${BASH_LOCALEDIR}" PACKAGE="${PACKAGE_NAME}")

# lib/intl first when it is built: everything else, the host tools included,
# finds libintl.h through BASH_INTL_INCLUDES.
if(USE_INCLUDED_LIBINTL)
  add_subdirectory(lib/intl)
endif()

# How a loadable builtin is compiled and linked, for bash.pc and the
# loadables' Makefile.inc: support/shobj-conf's values, from CMake's
# knowledge of the platform, with shobj-conf's own for macOS.
macro(bash_shobj_flags)
  set(SHOBJ_CC "${CMAKE_C_COMPILER}")
  set(SHOBJ_LD "\${CC}")
  set(SHOBJ_XLDFLAGS "")
  set(SHOBJ_LIBS "")
  if(APPLE)
    set(SHOBJ_CFLAGS -fno-common)
    set(SHOBJ_LDFLAGS "-dynamiclib -dynamic -undefined dynamic_lookup")
  else()
    set(SHOBJ_CFLAGS "${CMAKE_SHARED_LIBRARY_C_FLAGS}")
    set(SHOBJ_LDFLAGS "${CMAKE_SHARED_LIBRARY_CREATE_C_FLAGS}")
    if(CMAKE_SHARED_LIBRARY_SONAME_C_FLAG)
      string(APPEND SHOBJ_LDFLAGS " ${CMAKE_SHARED_LIBRARY_SONAME_C_FLAG}$@")
    endif()
  endif()
endmacro()

# Host tools: programs bash's build runs to generate sources, compiled like
# the top directory's objects but without profiling (CCFLAGS_FOR_BUILD).
# Targets are named bash-<tool>, so that a project bash is added to keeps its
# own names; the files keep theirs.
function(bash_build_tool name)
  add_executable(bash-${name} ${ARGN})
  set_target_properties(bash-${name} PROPERTIES OUTPUT_NAME ${name})
  target_compile_definitions(bash-${name} PRIVATE ${BASH_SYSTEM_DEFINITIONS} SHELL)
  target_include_directories(bash-${name} PRIVATE
    "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/lib" ${BASH_INTL_INCLUDES})
  target_compile_options(bash-${name} PRIVATE ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG} ${MALLOC_DEBUG})
endfunction()

# mksignames writes signames.h, the table of signal names; it and the
# BUILDTOOL copy of support/signames.c are compiled for the build host.
bash_build_tool(mksignames support/mksignames.c support/signames.c)
target_compile_definitions(bash-mksignames PRIVATE BUILDTOOL)
# Run as ./mksignames, which it writes into the header's first line.
add_custom_command(OUTPUT signames.h
  COMMAND ./$<TARGET_FILE_NAME:bash-mksignames> "${CMAKE_CURRENT_BINARY_DIR}/signames.h"
  WORKING_DIRECTORY $<TARGET_FILE_DIR:bash-mksignames>
  DEPENDS bash-mksignames
  COMMENT "Generating signames.h")

add_custom_target(bash-generated-headers DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/signames.h")

# mksyntax writes syntax.c, the character class table.
bash_build_tool(mksyntax mksyntax.c)
add_custom_command(OUTPUT syntax.c
  COMMAND bash-mksyntax -o syntax.c
  DEPENDS bash-mksyntax
  COMMENT "Generating syntax.c")

# bashversion prints the version; bashbug and the tests ask it.
add_library(bash-buildversion OBJECT version.c)
target_compile_definitions(bash-buildversion PRIVATE ${BASH_SYSTEM_DEFINITIONS} SHELL BUILDTOOL)
target_include_directories(bash-buildversion PRIVATE
  "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/lib" ${BASH_INTL_INCLUDES})
target_compile_options(bash-buildversion PRIVATE ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG} ${MALLOC_DEBUG})
bash_build_tool(bashversion support/bashversion.c $<TARGET_OBJECTS:bash-buildversion>)

# --- the libraries -----------------------------------------------------------
add_subdirectory(builtins)
add_subdirectory(lib/glob)
add_subdirectory(lib/sh)
if(BASH_READLINE OR BASH_HISTORY OR BASH_BANG_HISTORY)
  if(NOT BASH_INSTALLED_READLINE)
    add_subdirectory(lib/readline)
  endif()
endif()
add_subdirectory(lib/tilde)
if(BASH_MALLOC)
  add_subdirectory(lib/malloc)
elseif(NOT ac_cv_func_alloca_works)
  # Without the bash malloc, libmalloc.a carries only the C alloca.
  add_subdirectory(lib/malloc)
endif()
if(BASH_BUILD_TERMCAP)
  add_subdirectory(lib/termcap)
endif()

# --- bash --------------------------------------------------------------------
set(BASH_ARRAY_SOURCE array.c)
if(BASH_ALT_ARRAY_IMPLEMENTATION)
  set(BASH_ARRAY_SOURCE array2.c)
endif()
set(BASH_SIGLIST_SOURCE "")
if(BASH_SIGLIST_O)
  set(BASH_SIGLIST_SOURCE siglist.c)
endif()
add_executable(bash
  shell.c eval.c y.tab.c general.c make_cmd.c print_cmd.c
  dispose_cmd.c execute_cmd.c variables.c copy_cmd.c error.c
  expr.c flags.c ${BASH_JOBS_SOURCE} subst.c hashcmd.c hashlib.c mailcheck.c
  trap.c input.c unwind_prot.c pathexp.c sig.c test.c version.c
  alias.c ${BASH_ARRAY_SOURCE} arrayfunc.c assoc.c braces.c bracecomp.c bashhist.c
  bashline.c ${BASH_SIGLIST_SOURCE} list.c stringlib.c locale.c findcmd.c redir.c
  pcomplete.c pcomplib.c "${CMAKE_CURRENT_BINARY_DIR}/syntax.c" xmalloc.c)
add_dependencies(bash bash-generated-headers)
target_compile_definitions(bash PRIVATE ${BASH_SYSTEM_DEFINITIONS} SHELL)
target_include_directories(bash PRIVATE
  "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/lib" ${BASH_INTL_INCLUDES})
target_compile_options(bash PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG} ${MALLOC_DEBUG})
target_link_options(bash PRIVATE ${BASH_PROFILE_FLAGS})
if(BASH_INSTALLED_READLINE)
  target_include_directories(bash PRIVATE "${BASH_READLINE_INCLUDE_DIR}")
endif()
# configure's LOCAL_LDFLAGS: -rdynamic (on Linux and the BSDs) exports bash's
# symbols to the loadable builtins enable -f loads.
if(LOCAL_LDFLAGS STREQUAL "-rdynamic")
  set_target_properties(bash PROPERTIES ENABLE_EXPORTS ON DEFINE_SYMBOL "")
else()
  target_link_options(bash PRIVATE ${LOCAL_LDFLAGS})
endif()

# The link order of the Makefile's LIBS: builtins, glob, sh, readline,
# history, termcap, tilde, malloc, intl, iconv, the local libraries, and what
# configure added (-ldl ...).
set(BASH_LINK bash-builtins bash-glob bash-sh)
if(BASH_READLINE)
  if(BASH_INSTALLED_READLINE)
    list(APPEND BASH_LINK ${BASH_READLINE_LIBRARY})
  else()
    list(APPEND BASH_LINK bash-readline)
  endif()
endif()
if(BASH_HISTORY OR BASH_BANG_HISTORY)
  if(BASH_INSTALLED_READLINE)
    list(APPEND BASH_LINK ${BASH_HISTORY_LIBRARY})
  else()
    list(APPEND BASH_LINK bash-history)
  endif()
endif()
list(APPEND BASH_LINK ${TERMCAP_LIB} bash-tilde)
if(TARGET bash-malloc)
  list(APPEND BASH_LINK bash-malloc)
endif()
# The Makefile's INTL_LIB, then LIBICONV, which lib/sh needs on its own.
if(USE_INCLUDED_LIBINTL)
  list(APPEND BASH_LINK bash-intl ${LIBICONV} ${LIBTHREAD})
else()
  list(APPEND BASH_LINK ${LIBINTL})
endif()
list(APPEND BASH_LINK ${LIBICONV})
list(APPEND BASH_LINK ${LOCAL_LIBS} ${BASH_LIBS})
target_link_libraries(bash PRIVATE ${BASH_LINK})

# The loadable builtins need dlopen; the headers they compile against are
# installed with them (see the installation section).
if(ac_cv_func_dlopen)
  option(BASH_LOADABLES "build and install the example loadable builtins" ON)
else()
  set(BASH_LOADABLES OFF)
endif()
set(_headers_exclude "")
if(NOT BASH_LOADABLES)
  set(_headers_exclude EXCLUDE_FROM_ALL)
endif()
add_subdirectory(support)

# Built inside another project (add_subdirectory), bash leaves out what only
# its own tree wants: the test suite, which would join the parent's ctest,
# and the documentation targets, whose names are generic.
option(BASH_TESTS "add the bash test suite to ctest" ${PROJECT_IS_TOP_LEVEL})
option(BASH_DOC "add the targets that format the documentation (doc, doc-info, ...)" ${PROJECT_IS_TOP_LEVEL})
if(BASH_DOC)
  add_subdirectory(doc)
endif()

# --- the test suite ----------------------------------------------------------
#
# `ctest` runs tests/run-all (run-minimal for a minimal configuration) the way
# `make tests` did: from the source tree's tests directory, with recho, zecho,
# printenv and xcase first on PATH. The scripts compare outputs themselves and
# print the differences; they do not fail on them.
if(BASH_TESTS)
  enable_testing()
  set(BASH_TESTS_BIN "${PROJECT_BINARY_DIR}/tests")
  foreach(_tool recho zecho printenv xcase)
    bash_build_tool(${_tool} support/${_tool}.c)
    set_target_properties(bash-${_tool} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${BASH_TESTS_BIN}")
  endforeach()
  if(BASH_MINIMAL_CONFIG)
    set(TESTSCRIPT run-minimal)
  else()
    set(TESTSCRIPT run-all)
  endif()
  add_test(NAME bash-tests
    COMMAND ${CMAKE_COMMAND} -E env
      "BUILD_DIR=${PROJECT_BINARY_DIR}" "PATH=${BASH_TESTS_BIN}:$ENV{PATH}"
      "THIS_SH=$<TARGET_FILE:bash>"
      sh ${TESTSCRIPT}
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/tests")
  set_tests_properties(bash-tests PROPERTIES TIMEOUT 3600)
endif()

# --- loadable builtins ---------------------------------------------------------
if(BASH_LOADABLES)
  add_subdirectory(examples/loadables)
endif()

# --- installation --------------------------------------------------------------
install(TARGETS bash DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES CHANGES COMPAT NEWS POSIX RBASH README doc/FAQ doc/INTRO
  DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(FILES doc/bash.1 doc/bashbug.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
install(FILES doc/bash.info DESTINATION ${CMAKE_INSTALL_INFODIR})
# Update the info directory when install-info is there, as `make install` did.
install(CODE "
  find_program(BASH_INSTALL_INFO install-info)
  if(BASH_INSTALL_INFO)
    set(_infodir \"\$ENV{DESTDIR}${CMAKE_INSTALL_FULL_INFODIR}\")
    execute_process(COMMAND \"\${BASH_INSTALL_INFO}\" --dir-file=\${_infodir}/dir \${_infodir}/bash.info)
  endif()")
set(BASH_HTMLDIR "${CMAKE_INSTALL_DOCDIR}" CACHE PATH "install bash.html and bashref.html here (empty: do not)")
if(BASH_HTMLDIR)
  install(FILES doc/bash.html doc/bashref.html DESTINATION "${BASH_HTMLDIR}")
endif()
if(USE_NLS)
  # The message catalogs ship compiled (po/*.gmo).
  file(STRINGS po/LINGUAS _linguas REGEX "^[^#]")
  string(REPLACE " " ";" _linguas "${_linguas}")
  foreach(_lang IN LISTS _linguas)
    if(_lang AND EXISTS "${PROJECT_SOURCE_DIR}/po/${_lang}.gmo")
      install(FILES po/${_lang}.gmo DESTINATION ${CMAKE_INSTALL_LOCALEDIR}/${_lang}/LC_MESSAGES
        RENAME bash.mo)
    endif()
  endforeach()
endif()

# The headers loadable builtins compile against: installed with the loadable
# builtins, as `make install` did through their install-dev, and on their
# own with `cmake --install build --component headers` (`make
# install-headers`).
set(BASH_HEADERSDIR "${CMAKE_INSTALL_INCLUDEDIR}/${PACKAGE_NAME}")

install(FILES
  shell.h bashjmp.h command.h syntax.h general.h error.h
  variables.h array.h assoc.h arrayfunc.h quit.h dispose_cmd.h
  make_cmd.h subst.h sig.h externs.h builtins.h
  bashtypes.h xmalloc.h config-top.h config-bot.h
  bashintl.h bashansi.h alias.h hashlib.h
  conftypes.h unwind_prot.h jobs.h siglist.h
  execute_cmd.h y.tab.h
  "${PROJECT_BINARY_DIR}/signames.h" "${PROJECT_BINARY_DIR}/config.h"
  "${PROJECT_BINARY_DIR}/pathnames.h" "${PROJECT_BINARY_DIR}/version.h"
  DESTINATION ${BASH_HEADERSDIR} COMPONENT headers ${_headers_exclude})
install(FILES
  include/posixstat.h include/ansi_stdlib.h include/filecntl.h include/posixdir.h
  include/memalloc.h include/stdc.h include/posixjmp.h include/posixwait.h
  include/posixtime.h include/systimes.h include/unionwait.h include/maxpath.h
  include/shtty.h include/typemax.h include/ocache.h include/chartypes.h
  include/gettext.h include/shmbchar.h include/shmbutil.h include/stat-time.h
  include/posixselect.h include/timer.h include/unlocked-io.h
  DESTINATION ${BASH_HEADERSDIR}/include COMPONENT headers ${_headers_exclude})
install(FILES builtins/bashgetopt.h builtins/common.h builtins/getopt.h
  "${PROJECT_BINARY_DIR}/builtins/builtext.h"
  DESTINATION ${BASH_HEADERSDIR}/builtins COMPONENT headers ${_headers_exclude})
