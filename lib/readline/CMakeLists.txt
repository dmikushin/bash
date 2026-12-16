# libreadline and libhistory, each when the shell uses it. The history
# objects are compiled once and go into both archives, as the Makefile's
# HISTOBJ did.
set(_includes
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/lib")

add_library(bash-history-objects OBJECT
  history.c histexpand.c histfile.c histsearch.c shell.c savestring.c
  mbutil.c xmalloc.c xfree.c)
set(_targets bash-history-objects)

if(BASH_READLINE)
  add_library(bash-readline STATIC
    readline.c vi_mode.c funmap.c keymaps.c parens.c search.c
    rltty.c complete.c bind.c isearch.c display.c signals.c
    util.c kill.c undo.c macro.c input.c callback.c terminal.c
    text.c nls.c misc.c tilde.c colors.c parse-colors.c compat.c
    $<TARGET_OBJECTS:bash-history-objects>)
  set_target_properties(bash-readline PROPERTIES OUTPUT_NAME readline)
  # tilde.c is lib/tilde's, built here as part of readline.
  set_source_files_properties(tilde.c PROPERTIES COMPILE_DEFINITIONS READLINE_LIBRARY)
  list(APPEND _targets bash-readline)
endif()

if(BASH_HISTORY OR BASH_BANG_HISTORY)
  add_library(bash-history STATIC $<TARGET_OBJECTS:bash-history-objects>)
  set_target_properties(bash-history PROPERTIES OUTPUT_NAME history)
endif()

foreach(_target IN LISTS _targets)
  target_compile_definitions(${_target} PRIVATE SHELL)
  target_include_directories(${_target} PRIVATE ${_includes})
  target_compile_options(${_target} PRIVATE ${STYLE_CFLAGS} ${LOCAL_CFLAGS} ${DEBUG})
endforeach()
