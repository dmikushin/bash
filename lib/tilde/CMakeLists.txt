# libtilde: tilde expansion.
bash_cxx(tilde.c)
add_library(bash-tilde STATIC tilde.c)
set_target_properties(bash-tilde PROPERTIES OUTPUT_NAME tilde)
target_compile_definitions(bash-tilde PRIVATE SHELL)
target_include_directories(bash-tilde PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/lib")
target_compile_options(bash-tilde PRIVATE ${BASH_PROFILE_FLAGS} ${STYLE_CFLAGS} ${LOCAL_CFLAGS})
bash_proof_clone(bash-proof-tilde bash-tilde)
