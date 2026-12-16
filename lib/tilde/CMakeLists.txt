# libtilde: tilde expansion.
add_library(tilde STATIC tilde.c)
target_compile_definitions(tilde PRIVATE SHELL)
target_include_directories(tilde PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/lib")
target_compile_options(tilde PRIVATE ${STYLE_CFLAGS} ${DEBUG})
