# libhistory, when the shell uses it.
set(_includes
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/lib")

add_library(bash-history-objects OBJECT
  history.c histexpand.c histfile.c histsearch.c shell.c savestring.c
  mbutil.c xmalloc.c xfree.c)
set(_targets bash-history-objects)

if(BASH_HISTORY OR BASH_BANG_HISTORY)
  add_library(bash-history STATIC $<TARGET_OBJECTS:bash-history-objects>)
  set_target_properties(bash-history PROPERTIES OUTPUT_NAME history)
endif()

foreach(_target IN LISTS _targets)
  target_compile_definitions(${_target} PRIVATE SHELL)
  target_include_directories(${_target} PRIVATE ${_includes})
  target_compile_options(${_target} PRIVATE ${STYLE_CFLAGS} ${LOCAL_CFLAGS} ${DEBUG})
endforeach()
