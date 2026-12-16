# libtermcap: GNU termcap, for systems with no termcap library of their own.
# Its Makefile compiled it without SHELL and without the style flags.
add_library(termcap STATIC termcap.c tparam.c)
target_include_directories(termcap PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/lib" "${CMAKE_CURRENT_SOURCE_DIR}")
