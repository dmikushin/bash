# libbuiltins: the shell builtins. mkbuiltins turns each .def file into its
# C source, and all of them together into builtins.c (the table) and
# builtext.h (the declarations).
set(BASH_DEFS
  alias.def break.def builtin.def caller.def cd.def colon.def
  command.def declare.def echo.def enable.def eval.def getopts.def
  exec.def exit.def hash.def help.def
  jobs.def kill.def let.def read.def return.def set.def setattr.def
  shift.def source.def test.def times.def trap.def type.def
  ulimit.def umask.def wait.def reserved.def pushd.def shopt.def
  printf.def mapfile.def)
list(TRANSFORM BASH_DEFS PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/" OUTPUT_VARIABLE _def_paths)

set(_includes
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/lib" "${CMAKE_CURRENT_SOURCE_DIR}"
 )

# The build tools of this directory, compiled like its objects.
function(bash_builtins_tool name)
  bash_cxx(${ARGN})
  add_executable(bash-${name} ${ARGN})
  set_target_properties(bash-${name} PROPERTIES OUTPUT_NAME ${name})
  target_compile_definitions(bash-${name} PRIVATE SHELL)
  target_include_directories(bash-${name} PRIVATE ${_includes})
  target_compile_options(bash-${name} PRIVATE ${BASH_PROFILE_FLAGS} ${STYLE_CFLAGS} ${LOCAL_CFLAGS} ${DEBUG})
endfunction()
bash_builtins_tool(mkbuiltins mkbuiltins.c)

# --enable-separate-helpfiles: the long help texts live in files under
# HELPDIR instead of in the shell; --disable-single-help-strings splits each
# into lines.
set(_helpdir_define "")
if(BASH_SEPARATE_HELPFILES)
  set(BASH_HELPDIR "${CMAKE_INSTALL_FULL_DATADIR}/bash/helpfiles" CACHE PATH
    "where the help builtin finds its help files")
  set(_helpdir_define -H "${BASH_HELPDIR}")
endif()
set(_helpstrings "")
if(NOT BASH_SINGLE_HELP_STRINGS)
  set(_helpstrings -S)
endif()

add_custom_command(OUTPUT builtext.h builtins.c
  COMMAND bash-mkbuiltins -externfile builtext.h -includefile builtext.h
    -structfile builtins.c -noproduction -D "${CMAKE_CURRENT_SOURCE_DIR}"
    ${_helpdir_define} ${_helpstrings} ${_def_paths}
  DEPENDS bash-mkbuiltins ${_def_paths}
  COMMENT "Generating builtins.c and builtext.h")

# bash_class.h includes builtext.h, so every bash source needs the generated
# headers to exist first; order it as a target in this directory, where the
# files are made.
add_custom_target(bash-builtin-headers DEPENDS builtext.h builtins.c)

set(_generated "")
foreach(_def IN LISTS BASH_DEFS)
  if(_def STREQUAL "reserved.def")
    continue()   # documentation only: no functions, no object
  endif()
  string(REGEX REPLACE "\\.def$" ".c" _c "${_def}")
  add_custom_command(OUTPUT ${_c}
    COMMAND bash-mkbuiltins -D "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/${_def}"
    DEPENDS bash-mkbuiltins ${_def}
    COMMENT "Generating builtins/${_c}")
  list(APPEND _generated "${CMAKE_CURRENT_BINARY_DIR}/${_c}")
endforeach()

# pipesize.h: psize.sh measures the pipe buffer with psize.aux.
bash_builtins_tool(psize.aux psize.c)
add_custom_command(OUTPUT pipesize.h
  COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/psize.sh" > "${CMAKE_CURRENT_BINARY_DIR}/pipesize.h"
  WORKING_DIRECTORY $<TARGET_FILE_DIR:bash-psize.aux>
  DEPENDS bash-psize.aux psize.sh
  COMMENT "Generating pipesize.h")

set(_sources "${CMAKE_CURRENT_BINARY_DIR}/builtins.c" ${_generated}
  common.c evalfile.c evalstring.c getopt.c bashgetopt.c)
bash_cxx(${_sources})
add_library(bash-builtins STATIC ${_sources}
  "${CMAKE_CURRENT_BINARY_DIR}/builtext.h" "${CMAKE_CURRENT_BINARY_DIR}/pipesize.h")
set_target_properties(bash-builtins PROPERTIES OUTPUT_NAME builtins)
target_compile_definitions(bash-builtins PRIVATE SHELL)
target_include_directories(bash-builtins PRIVATE ${_includes})
target_compile_options(bash-builtins PRIVATE ${BASH_PROFILE_FLAGS} ${STYLE_CFLAGS} ${LOCAL_CFLAGS} ${DEBUG})
add_dependencies(bash-builtins bash-generated-headers)
bash_proof_clone(bash-proof-builtins bash-builtins)
if(TARGET bash-proof-builtins)
  add_dependencies(bash-proof-builtins bash-generated-headers)
endif()

if(BASH_SEPARATE_HELPFILES)
  # gen-helpfiles writes one file per builtin from a table mkbuiltins makes
  # without the functions.
  add_custom_command(OUTPUT tmpbuiltins.c tmpbuiltins.h
    COMMAND bash-mkbuiltins -externfile tmpbuiltins.h -structfile tmpbuiltins.c
      -noproduction -nofunctions -D "${CMAKE_CURRENT_SOURCE_DIR}" ${_helpstrings} ${_def_paths}
    DEPENDS bash-mkbuiltins ${_def_paths})
  bash_builtins_tool(gen-helpfiles gen-helpfiles.c
    "${CMAKE_CURRENT_BINARY_DIR}/tmpbuiltins.c" "${CMAKE_CURRENT_BINARY_DIR}/tmpbuiltins.h")
  add_custom_command(OUTPUT helpfiles.stamp
    COMMAND bash-gen-helpfiles ${_helpdir_define}
    COMMAND ${CMAKE_COMMAND} -E touch helpfiles.stamp
    DEPENDS bash-gen-helpfiles)
  add_custom_target(bash-helpdoc ALL DEPENDS helpfiles.stamp)
  install(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/helpfiles/" DESTINATION "${BASH_HELPDIR}")
endif()
