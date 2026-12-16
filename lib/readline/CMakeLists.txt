# libreadline and libhistory. The history objects are compiled once and go
# into both archives, as the Makefile's HISTOBJ did.
set(_includes
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/lib")

add_library(readline-history-objects OBJECT
  history.c histexpand.c histfile.c histsearch.c shell.c savestring.c
  mbutil.c xmalloc.c xfree.c)

add_library(readline STATIC
  readline.c vi_mode.c funmap.c keymaps.c parens.c search.c
  rltty.c complete.c bind.c isearch.c display.c signals.c
  util.c kill.c undo.c macro.c input.c callback.c terminal.c
  text.c nls.c misc.c tilde.c colors.c parse-colors.c compat.c
  $<TARGET_OBJECTS:readline-history-objects>)
# tilde.c is lib/tilde's, built here as part of readline.
set_source_files_properties(tilde.c PROPERTIES COMPILE_DEFINITIONS READLINE_LIBRARY)

add_library(history STATIC $<TARGET_OBJECTS:readline-history-objects>)

foreach(_target readline-history-objects readline)
  target_compile_definitions(${_target} PRIVATE SHELL)
  target_include_directories(${_target} PRIVATE ${_includes})
  target_compile_options(${_target} PRIVATE ${STYLE_CFLAGS} ${DEBUG})
endforeach()
