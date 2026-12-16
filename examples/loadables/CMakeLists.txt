# The example loadable builtins (enable -f), and what a third party needs to
# build its own against the installed headers: loadables.h, Makefile.inc and
# Makefile.sample.

set(BASH_LOADABLES_SUPPORTED
  print truefalse sleep finfo logname basename dirname fdflags
  tty pathchk tee head mkdir rmdir mkfifo mktemp printenv id whoami
  uname sync push ln unlink realpath strftime mypid setpgid seq rm
  accept csv dsv cut stat getconf kv strptime chmod fltexpr)
set(BASH_LOADABLES_OTHERS necho hello cat pushd asort)

set(_includes
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}/examples"
  "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/lib" "${PROJECT_SOURCE_DIR}/builtins"
  "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/include" "${PROJECT_BINARY_DIR}"
  "${PROJECT_BINARY_DIR}/lib" "${PROJECT_BINARY_DIR}/builtins" ${BASH_INTL_INCLUDES})

# Target names are global and some builtins share theirs with other targets
# (printenv): the target is loadable-<builtin>, the file <builtin>.
function(bash_loadable name)
  set(target loadable-${name})
  if(name STREQUAL "pushd")
    # The builtin's own source, compiled as a loadable.
    add_custom_command(OUTPUT pushd.c
      COMMAND bash-mkbuiltins -D "${PROJECT_SOURCE_DIR}/builtins" "${PROJECT_SOURCE_DIR}/builtins/pushd.def"
      DEPENDS bash-mkbuiltins "${PROJECT_SOURCE_DIR}/builtins/pushd.def")
    add_library(${target} MODULE "${CMAKE_CURRENT_BINARY_DIR}/pushd.c")
    target_compile_definitions(${target} PRIVATE PUSHD_AND_POPD LOADABLE_BUILTIN)
    target_compile_options(${target} PRIVATE -Wno-format-security)
  else()
    add_library(${target} MODULE ${name}.c)
    target_compile_definitions(${target} PRIVATE SHELL)
    target_compile_options(${target} PRIVATE ${LOCAL_CFLAGS} ${STYLE_CFLAGS})
  endif()
  # A loadable is named like the builtin it provides: no lib prefix, no
  # suffix.
  set_target_properties(${target} PROPERTIES PREFIX "" SUFFIX "" OUTPUT_NAME ${name} DEFINE_SYMBOL "")
  target_include_directories(${target} PRIVATE ${_includes})
  # support/shobj-conf's link: named for itself (-soname on ELF), and on
  # macOS resolving bash's symbols when it is loaded.
  if(CMAKE_SHARED_LIBRARY_SONAME_C_FLAG)
    target_link_options(${target} PRIVATE "${CMAKE_SHARED_LIBRARY_SONAME_C_FLAG}${name}")
  endif()
  if(APPLE)
    target_link_options(${target} PRIVATE -undefined dynamic_lookup)
  endif()
  add_dependencies(${target} bash-generated-headers bash-builtins)
endfunction()

foreach(_name IN LISTS BASH_LOADABLES_SUPPORTED BASH_LOADABLES_OTHERS)
  bash_loadable(${_name})
endforeach()
target_link_libraries(loadable-fltexpr PRIVATE m)

# `make install` installed the supported ones; the others are examples to
# read.
set(BASH_LOADABLESDIR "${CMAKE_INSTALL_LIBDIR}/bash")
foreach(_name IN LISTS BASH_LOADABLES_OTHERS)
  set_target_properties(loadable-${_name} PROPERTIES EXCLUDE_FROM_ALL ON)
endforeach()
list(TRANSFORM BASH_LOADABLES_SUPPORTED PREPEND loadable- OUTPUT_VARIABLE _targets)
install(TARGETS ${_targets} LIBRARY DESTINATION "${BASH_LOADABLESDIR}")

# Makefile.inc and Makefile.sample, for building loadables with make
# against an installed bash.
set(prefix "${CMAKE_INSTALL_PREFIX}")
set(exec_prefix "\${prefix}")
set(bindir "\${exec_prefix}/${CMAKE_INSTALL_BINDIR}")
set(libdir "\${exec_prefix}/${CMAKE_INSTALL_LIBDIR}")
set(includedir "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
set(datarootdir "\${prefix}/${CMAKE_INSTALL_DATAROOTDIR}")
set(infodir "\${datarootdir}/info")
set(loadablesdir "\${libdir}/bash")
set(headersdir "\$(includedir)/\$(PACKAGE_NAME)")
set(srcdir "${CMAKE_CURRENT_SOURCE_DIR}")
set(top_srcdir "${PROJECT_SOURCE_DIR}")
set(BUILD_DIR "${PROJECT_BINARY_DIR}")
set(SET_MAKE "")
set(MAKE_SHELL /bin/sh)
set(CC "${CMAKE_C_COMPILER}")
string(TOUPPER "${CMAKE_BUILD_TYPE}" _build_type)
string(STRIP "${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_${_build_type}}" CFLAGS)
set(CPPFLAGS "")
set(LDFLAGS "${CMAKE_SHARED_LINKER_FLAGS}")
set(DEFS -DHAVE_CONFIG_H)
set(LOCAL_DEFS -DSHELL)
list(JOIN LOCAL_CFLAGS " " LOCAL_CFLAGS)
find_program(BASH_INSTALL install)
set(INSTALL "${BASH_INSTALL} -c")
set(INSTALL_PROGRAM "\${INSTALL}")
set(INSTALL_SCRIPT "\${INSTALL}")
set(INSTALL_DATA "\${INSTALL} -m 644")
if(USE_INCLUDED_LIBINTL)
  set(INTL_INC "-I${PROJECT_SOURCE_DIR}/lib/intl -I${PROJECT_BINARY_DIR}/lib/intl")
  set(LIBINTL_H "${PROJECT_BINARY_DIR}/lib/intl/libintl.h")
else()
  set(INTL_INC "")
  set(LIBINTL_H "")
endif()
set(SHOBJ_STATUS supported)
set(SHOBJ_CC "${CMAKE_C_COMPILER}")
set(SHOBJ_CFLAGS "${CMAKE_SHARED_LIBRARY_C_FLAGS}")
set(SHOBJ_LD "\${CC}")
set(SHOBJ_LDFLAGS "${CMAKE_SHARED_LIBRARY_CREATE_C_FLAGS}")
if(CMAKE_SHARED_LIBRARY_SONAME_C_FLAG)
  string(APPEND SHOBJ_LDFLAGS " ${CMAKE_SHARED_LIBRARY_SONAME_C_FLAG}$@")
endif()
set(SHOBJ_XLDFLAGS "")
set(SHOBJ_LIBS "")
configure_file(Makefile.inc.in Makefile.inc @ONLY)
configure_file(Makefile.sample.in Makefile.sample @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/Makefile.inc" "${CMAKE_CURRENT_BINARY_DIR}/Makefile.sample"
  loadables.h DESTINATION "${BASH_LOADABLESDIR}")
