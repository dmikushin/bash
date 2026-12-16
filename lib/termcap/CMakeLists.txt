# libtermcap: GNU termcap, for systems with no termcap library of their own.
# Its Makefile compiled it without SHELL and without the style flags.
add_library(bash-termcap STATIC termcap.c tparam.c)
set_target_properties(bash-termcap PROPERTIES OUTPUT_NAME termcap)
target_include_directories(bash-termcap PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/lib" "${CMAKE_CURRENT_SOURCE_DIR}")
