# man2html, bashbug and bash.pc.

# man2html turns the manual pages into HTML; built with the shell, as
# `make all` did.
add_executable(bash-man2html man2html.c)
set_target_properties(bash-man2html PROPERTIES OUTPUT_NAME man2html)
target_compile_definitions(bash-man2html PRIVATE SHELL)
target_include_directories(bash-man2html PRIVATE "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}")
target_compile_options(bash-man2html PRIVATE ${BASH_PROFILE_FLAGS} ${STYLE_CFLAGS} ${LOCAL_CFLAGS})

# bashbug: the bug report script, with this build's description and patch
# level filled in.
set(CC "${CMAKE_C_COMPILER}")
string(TOUPPER "${CMAKE_BUILD_TYPE}" _build_type)
string(STRIP "${CMAKE_C_FLAGS} ${CMAKE_C_FLAGS_${_build_type}}" CFLAGS)
configure_file(bashbug.sh.in bashbug.sh @ONLY)
file(READ "${CMAKE_CURRENT_BINARY_DIR}/bashbug.sh" _bashbug)
string(REPLACE "!PATCHLEVEL!" "${PATCHLEVEL}" _bashbug "${_bashbug}")
file(WRITE "${PROJECT_BINARY_DIR}/bashbug" "${_bashbug}")
file(CHMOD "${PROJECT_BINARY_DIR}/bashbug"
  PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
  WORLD_READ WORLD_EXECUTE)
install(PROGRAMS "${PROJECT_BINARY_DIR}/bashbug" DESTINATION ${CMAKE_INSTALL_BINDIR})

# bash.pc: how a loadable builtin compiles against the installed headers.
set(prefix "${CMAKE_INSTALL_PREFIX}")
set(exec_prefix "\${prefix}")
set(includedir "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
set(libdir "\${exec_prefix}/${CMAKE_INSTALL_LIBDIR}")
set(loadablesdir "\${libdir}/bash")
set(DEFS -DHAVE_CONFIG_H)
set(LOCAL_DEFS -DSHELL)
list(JOIN LOCAL_CFLAGS " " LOCAL_CFLAGS)
set(SHOBJ_CC "${CMAKE_C_COMPILER}")
set(SHOBJ_CFLAGS "${CMAKE_SHARED_LIBRARY_C_FLAGS}")
set(SHOBJ_LD "\${CC}")
set(SHOBJ_LDFLAGS "${CMAKE_SHARED_LIBRARY_CREATE_C_FLAGS}")
if(CMAKE_SHARED_LIBRARY_SONAME_C_FLAG)
  string(APPEND SHOBJ_LDFLAGS " ${CMAKE_SHARED_LIBRARY_SONAME_C_FLAG}$@")
endif()
set(SHOBJ_XLDFLAGS "")
set(SHOBJ_LIBS "")
configure_file(bash.pc.in "${PROJECT_BINARY_DIR}/bash.pc" @ONLY)
install(FILES "${PROJECT_BINARY_DIR}/bash.pc" DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
  COMPONENT headers ${_headers_exclude})
