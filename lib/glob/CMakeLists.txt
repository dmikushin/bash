# libglob: bash's pattern matching and pathname expansion.
bash_cxx(glob.c strmatch.c smatch.c xmbsrtowcs.c gmisc.c)
add_library(bash-glob STATIC glob.c strmatch.c smatch.c xmbsrtowcs.c gmisc.c)
set_target_properties(bash-glob PROPERTIES OUTPUT_NAME glob)
target_compile_definitions(bash-glob PRIVATE SHELL)
target_include_directories(bash-glob PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/lib")
target_compile_options(bash-glob PRIVATE ${BASH_PROFILE_FLAGS} ${STYLE_CFLAGS} ${LOCAL_CFLAGS})
bash_proof_clone(bash-proof-glob bash-glob)
