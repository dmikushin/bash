# man2html and bashbug.

# man2html turns the manual pages into HTML; built with the shell, as
# `make all` did.
bash_cxx(man2html.c)
add_executable(bash-man2html man2html.c)
set_target_properties(bash-man2html PROPERTIES OUTPUT_NAME man2html)
target_compile_definitions(bash-man2html PRIVATE SHELL)
target_include_directories(bash-man2html PRIVATE "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}")
target_compile_options(bash-man2html PRIVATE ${BASH_PROFILE_FLAGS} ${STYLE_CFLAGS} ${LOCAL_CFLAGS})

# bashbug: the bug report script, with this build's description and patch
# level filled in.
set(CC "${CMAKE_CXX_COMPILER}")
string(TOUPPER "${CMAKE_BUILD_TYPE}" _build_type)
string(STRIP "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${_build_type}}" CFLAGS)
configure_file(bashbug.sh.in bashbug.sh @ONLY)
file(READ "${CMAKE_CURRENT_BINARY_DIR}/bashbug.sh" _bashbug)
string(REPLACE "!PATCHLEVEL!" "${PATCHLEVEL}" _bashbug "${_bashbug}")
file(WRITE "${PROJECT_BINARY_DIR}/bashbug" "${_bashbug}")
file(CHMOD "${PROJECT_BINARY_DIR}/bashbug"
  PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
  WORLD_READ WORLD_EXECUTE)
install(PROGRAMS "${PROJECT_BINARY_DIR}/bashbug" DESTINATION ${CMAKE_INSTALL_BINDIR})

