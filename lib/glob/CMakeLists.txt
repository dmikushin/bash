# libglob: bash's pattern matching and pathname expansion.
add_library(glob STATIC glob.c strmatch.c smatch.c xmbsrtowcs.c gmisc.c)
target_compile_definitions(glob PRIVATE SHELL)
target_include_directories(glob PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/lib")
target_compile_options(glob PRIVATE ${STYLE_CFLAGS} ${DEBUG})
