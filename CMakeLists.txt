# GNU Bash, built with CMake.
#
# This replaces the autoconf/make build: configure.ac's checks are in
# cmake/BashConfigure.cmake (with the test programs configure ran), the
# templates configure substituted are configured with configure_file(), and
# each directory's Makefile.in became its CMakeLists.txt. The options keep
# configure's names: --enable-foo-bar is BASH_FOO_BAR.
cmake_minimum_required(VERSION 3.25)

# configure's CFLAGS when none were given: "-g -O2", and with GCC the style
# flags below. A build type or CMAKE_C_FLAGS from the user replace them.
if(NOT DEFINED CMAKE_C_FLAGS AND NOT DEFINED ENV{CFLAGS} AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_C_FLAGS_INIT "-g -O2")
  set(BASH_AUTO_CFLAGS ON)
endif()
if(NOT DEFINED CMAKE_CXX_FLAGS AND NOT DEFINED ENV{CXXFLAGS} AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_CXX_FLAGS_INIT "-g -O2")
  set(BASH_AUTO_CFLAGS ON)
endif()

# bash is C++: every source below is compiled as C++17. The C language is
# enabled only for configure's probe programs, which CMake's check modules
# compile as C (they decide the config.h defines, not the shell's objects).
project(bash VERSION 5.3 DESCRIPTION "GNU Bourne Again SHell" LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# The shell keeps C idioms: no exceptions or RTTI to unwind through setjmp,
# and or/not/and are ordinary identifiers in its sources.
add_compile_options(-fno-exceptions -fno-rtti -fno-operator-names)

# Compile the sources among ARGN as C++ although the files carry the .c
# suffix. Headers and generator expressions in the same list are left alone.
function(bash_cxx)
  foreach(_src IN LISTS ARGN)
    if(_src MATCHES "\\.c$")
      set_source_files_properties("${_src}" PROPERTIES LANGUAGE CXX)
    endif()
  endforeach()
endfunction()

# Stage-4 proof checks (proof/README.md): the shell's objects are checked for
# writable storage, unclassified imports and constructors, against allowlists
# that may only shrink.  Attribution needs no inlining, so the objects are
# built again at -O0 as OBJECT libraries that are never linked; the check
# itself is `bash-proof` in ctest.  bash_proof_clone() makes the -O0 twin of
# an existing target from its sources and flags.
option(BASH_PROOF_CHECKS "build the -O0 proof objects and run the proof checks in ctest" ON)
function(bash_proof_clone name base)
  if(NOT BASH_PROOF_CHECKS)
    return()
  endif()
  get_target_property(_srcs ${base} SOURCES)
  bash_cxx(${_srcs})
  add_library(${name} OBJECT ${_srcs})
  get_target_property(_incs ${base} INCLUDE_DIRECTORIES)
  if(_incs)
    target_include_directories(${name} PRIVATE ${_incs})
  endif()
  get_target_property(_defs ${base} COMPILE_DEFINITIONS)
  if(_defs)
    target_compile_definitions(${name} PRIVATE ${_defs})
  endif()
  get_target_property(_opts ${base} COMPILE_OPTIONS)
  if(NOT _opts)
    set(_opts "")
  endif()
  # The real target's flags, then -O0 without debug info: the later -O wins.
  target_compile_options(${name} PRIVATE ${_opts} -O0 -g0)
  # Generated headers every source may include: bash_class.h includes the
  # builtin table header, trap.c includes signames.h.
  if(TARGET bash-builtin-headers)
    add_dependencies(${name} bash-builtin-headers)
  endif()
  if(TARGET bash-generated-headers)
    add_dependencies(${name} bash-generated-headers)
  endif()
  set_property(GLOBAL APPEND PROPERTY BASH_PROOF_TARGETS ${name})
endfunction()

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
if(RELSTATUS MATCHES "^(alp|bet|dev|rc|releng|maint)")
  set(DEBUG -DDEBUG)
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

# stdckdint.h is always the one in include/: a C library's header is not there on
# older systems, and C++ has none before C++26; the shim is the same C23 macros.
configure_file(include/stdckdint.in.h stdckdint.h COPYONLY)

# --- compiler flags all of bash shares ----------------------------------------

# configure's STYLE_CFLAGS: with GCC and the default CFLAGS, silence the two
# warnings bash's style triggers everywhere.
set(STYLE_CFLAGS "")
if(BASH_AUTO_CFLAGS AND BASH_GCC)
  set(STYLE_CFLAGS -Wno-parentheses -Wno-format-security)
endif()
# configure's PROFILE_FLAGS: compiled into the shell and the libraries whose
# Makefiles named it (not the top-level build tools), and linked into bash.
set(BASH_PROFILE_FLAGS "")
if(BASH_PROFILING)
  set(BASH_PROFILE_FLAGS -pg)
  set(DEBUG "")
endif()

# Every compilation sees config.h; the compile definitions configure passed
# on every command line.
add_compile_definitions(HAVE_CONFIG_H)

# The definitions the top-level Makefile gave its own objects (SYSTEM_FLAGS
# and LOCALE_DEFS) and its include path.
set(BASH_SYSTEM_DEFINITIONS
  PROGRAM="bash" CONF_HOSTTYPE="${host_cpu}" CONF_OSTYPE="${host_os}"
  CONF_MACHTYPE="${host}" CONF_VENDOR="${host_vendor}"
  PACKAGE="${PACKAGE_NAME}")

# Host tools: programs bash's build runs to generate sources, compiled like
# the top directory's objects but without profiling (CCFLAGS_FOR_BUILD).
# Targets are named bash-<tool>, so that a project bash is added to keeps its
# own names; the files keep theirs.
function(bash_build_tool name)
  bash_cxx(${ARGN})
  add_executable(bash-${name} ${ARGN})
  set_target_properties(bash-${name} PROPERTIES OUTPUT_NAME ${name})
  target_compile_definitions(bash-${name} PRIVATE ${BASH_SYSTEM_DEFINITIONS} SHELL)
  target_include_directories(bash-${name} PRIVATE
    "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/lib")
  target_compile_options(bash-${name} PRIVATE ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG})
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
bash_cxx(version.c)
add_library(bash-buildversion OBJECT version.c)
target_compile_definitions(bash-buildversion PRIVATE ${BASH_SYSTEM_DEFINITIONS} SHELL BUILDTOOL)
target_include_directories(bash-buildversion PRIVATE
  "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/lib")
target_compile_options(bash-buildversion PRIVATE ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG})
bash_build_tool(bashversion support/bashversion.c $<TARGET_OBJECTS:bash-buildversion>)

# --- the libraries -----------------------------------------------------------
add_subdirectory(builtins)
add_subdirectory(lib/glob)
add_subdirectory(lib/sh)
add_subdirectory(lib/tilde)
add_subdirectory(lib/tz)

# --- bash --------------------------------------------------------------------
set(BASH_ARRAY_SOURCE array.c)
if(BASH_ALT_ARRAY_IMPLEMENTATION)
  set(BASH_ARRAY_SOURCE array2.c)
endif()
set(BASH_SIGLIST_SOURCE "")
if(BASH_SIGLIST_O)
  set(BASH_SIGLIST_SOURCE siglist.c)
endif()
set(BASH_SOURCES
  shell.c eval.c y.tab.c general.c make_cmd.c print_cmd.c
  dispose_cmd.c execute_cmd.c variables.c copy_cmd.c error.c
  expr.c flags.c jobs.c subst.c hashcmd.c hashlib.c
  trap.c input.c unwind_prot.c pathexp.c sig.c test.c version.c
  alias.c ${BASH_ARRAY_SOURCE} arrayfunc.c assoc.c braces.c
  ${BASH_SIGLIST_SOURCE} list.c stringlib.c locale.c findcmd.c redir.c
  "${CMAKE_CURRENT_BINARY_DIR}/syntax.c" xmalloc.c spawn.c clone.c)
bash_cxx(${BASH_SOURCES})
# spawn.c runs in the vfork child, which shares this thread's TLS and must not
# call libc: a stack-protector canary would make it call __stack_chk_fail.
set_source_files_properties(spawn.c PROPERTIES COMPILE_OPTIONS "-fno-stack-protector")
# bash_class.h (included by every bash source) includes builtins/builtext.h,
# which mkbuiltins generates; make the generation an explicit ordering point so
# builds without a race (embedded add_subdirectory in particular) see it.
foreach(_t bash-core bash-api bash-glob bash-sh bash-tilde bash-buildversion bash-builtins)
  if(TARGET ${_t})
    add_dependencies(${_t} bash-builtin-headers)
  endif()
endforeach()

# stage 8 (DESIGN.md 8): the shell is a library, libbash.so, whose only
# exported symbols are the C API of bash_api.h; the thin CLI (cli.c) is one
# session through that API.  bash-core holds the shell objects the proof
# checks (bash-proof-main clones them); api.c is the boundary layer.
add_library(bash-core OBJECT ${BASH_SOURCES})
add_dependencies(bash-core bash-builtin-headers bash-generated-headers)
target_compile_definitions(bash-core PRIVATE ${BASH_SYSTEM_DEFINITIONS} SHELL)
target_include_directories(bash-core PRIVATE
  "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/lib")
target_compile_options(bash-core PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG})
set_target_properties(bash-core PROPERTIES POSITION_INDEPENDENT_CODE ON
  CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES)

bash_cxx(api.c)
add_library(bash-api OBJECT api.c)
add_dependencies(bash-api bash-builtin-headers bash-generated-headers)
target_compile_definitions(bash-api PRIVATE ${BASH_SYSTEM_DEFINITIONS} SHELL)
target_include_directories(bash-api PRIVATE
  "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/lib")
target_compile_options(bash-api PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG})
set_target_properties(bash-api PROPERTIES POSITION_INDEPENDENT_CODE ON
  CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES)

# The link order of the Makefile's LIBS: builtins, glob, sh, tilde, iconv, the local libraries, and what configure added.
set(BASH_LINK bash-builtins bash-glob bash-sh bash-tilde bash-tz)
# stage 7: clones run on pthreads (shared with the Docker builder's glibc)
find_package(Threads REQUIRED)
list(APPEND BASH_LINK Threads::Threads)
# LIBICONV: lib/sh converts \u escapes with iconv.
list(APPEND BASH_LINK ${LIBICONV})
list(APPEND BASH_LINK ${LOCAL_LIBS} ${BASH_LIBS})
# the static shell libraries become part of the shared libbash
set_target_properties(bash-builtins bash-glob bash-sh bash-tilde bash-tz
  PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(BASH_API_MAP "${CMAKE_CURRENT_BINARY_DIR}/bashlib.map")
file(GENERATE OUTPUT "${BASH_API_MAP}" CONTENT "{ global: bash_session_*; bash_config_init; local: *; };\n")
add_library(bashlib SHARED $<TARGET_OBJECTS:bash-core> $<TARGET_OBJECTS:bash-api>)
add_dependencies(bashlib bash-core bash-api)
target_link_libraries(bashlib PRIVATE ${BASH_LINK})
target_link_options(bashlib PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_LDFLAGS}
  "LINKER:--version-script=${BASH_API_MAP}")
set_property(TARGET bashlib APPEND PROPERTY LINK_DEPENDS "${BASH_API_MAP}")
set_target_properties(bashlib PROPERTIES OUTPUT_NAME bash)

# the thin CLI (stage 8): one session through the public API
bash_cxx(cli.c)
add_executable(bash cli.c)
target_compile_definitions(bash PRIVATE ${BASH_SYSTEM_DEFINITIONS} SHELL)
target_include_directories(bash PRIVATE
  "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/lib")
target_compile_options(bash PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG})
target_link_options(bash PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_LDFLAGS})
target_link_libraries(bash PRIVATE bashlib)

bash_proof_clone(bash-proof-main bash-core)
if(TARGET bash-proof-main)
  add_dependencies(bash-proof-main bash-builtin-headers)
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

# --- the proof checks (DESIGN.md section 5, stage 4) -------------------------
#
# The -O0 proof objects of every shell library, and `bash-proof`: proof.py
# over them against the allowlists in proof/ (storage, imports, constructors).
# A separate test from bash-tests: it is fast and belongs to every build, not
# only to the suite.  Built inside another project the objects have to be
# asked for, as bash itself is (dario-agent: dario-bash depends on
# bash-proof-objects).
if(BASH_PROOF_CHECKS)
  if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
  endif()
  get_property(_proof_targets GLOBAL PROPERTY BASH_PROOF_TARGETS)
  add_custom_target(bash-proof-objects ALL)
  set(_proof_lines "")
  foreach(_t IN LISTS _proof_targets)
    add_dependencies(bash-proof-objects ${_t})
    string(APPEND _proof_lines "$<TARGET_OBJECTS:${_t}>\n")
  endforeach()
  file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/proof-objects.txt" CONTENT "${_proof_lines}")
  find_package(Python3 COMPONENTS Interpreter)
  if(NOT Python3_Interpreter_FOUND)
    message(FATAL_ERROR "BASH_PROOF_CHECKS=ON needs python3: the proof checker is proof/proof.py")
  endif()
  add_test(NAME bash-proof
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/proof/proof.py"
      --build-dir "${CMAKE_CURRENT_BINARY_DIR}"
      --objects-from "${CMAKE_CURRENT_BINARY_DIR}/proof-objects.txt"
      --proof-dir "${PROJECT_SOURCE_DIR}/proof")
  set_tests_properties(bash-proof PROPERTIES TIMEOUT 300)

  # --- stage 5: the spawn child (DESIGN.md 6.2) -------------------------------
  # The child is exercised directly (fd table with numbers that collide with
  # their sources, failure report, cwd/umask/rlimits/signals), and the thin CLI
  # runs a script of external commands under a fork-denying seccomp filter -
  # proof check (d) of proof/README.md, as far as it stands at stage 5.
  add_executable(bash-spawn-test spawn_test.cc spawn.c)
  target_include_directories(bash-spawn-test PRIVATE "${PROJECT_SOURCE_DIR}")
  add_test(NAME bash-spawn-test COMMAND $<TARGET_FILE:bash-spawn-test>)
  set_tests_properties(bash-spawn-test PROPERTIES TIMEOUT 120)
  bash_cxx(proof/spawn_audit.c)
  add_executable(bash-spawn-audit proof/spawn_audit.c)
  add_test(NAME bash-spawn-audit
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/proof/spawn_audit.py"
      --helper $<TARGET_FILE:bash-spawn-audit> --bash $<TARGET_FILE:bash>)
  set_tests_properties(bash-spawn-audit PROPERTIES TIMEOUT 120)
  # --- stage 8: the public API (C and C++), including N concurrent instances --
  add_executable(bash-api-test api_test.c)
  target_include_directories(bash-api-test PRIVATE "${PROJECT_SOURCE_DIR}")
  target_link_libraries(bash-api-test PRIVATE bashlib Threads::Threads)
  target_compile_options(bash-api-test PRIVATE -Wall -Wextra)
  add_test(NAME bash-api-test COMMAND $<TARGET_FILE:bash-api-test>)
  set_tests_properties(bash-api-test PROPERTIES TIMEOUT 120)

  add_executable(bash-api-test-cpp api_test_cpp.cc)
  target_include_directories(bash-api-test-cpp PRIVATE "${PROJECT_SOURCE_DIR}")
  target_link_libraries(bash-api-test-cpp PRIVATE bashlib Threads::Threads)
  target_compile_options(bash-api-test-cpp PRIVATE -Wall -Wextra)
  add_test(NAME bash-api-test-cpp COMMAND $<TARGET_FILE:bash-api-test-cpp>)
  set_tests_properties(bash-api-test-cpp PROPERTIES TIMEOUT 120)

  # Built when the proof objects are asked for (inside dario-agent's build the
  # bash subdirectory is EXCLUDE_FROM_ALL and dario-bash depends on them).
  add_dependencies(bash-proof-objects bash-spawn-test bash-spawn-audit
    bash-api-test bash-api-test-cpp)
endif()

# --- installation --------------------------------------------------------------
install(TARGETS bash DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS bashlib LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
set_target_properties(bash PROPERTIES INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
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

