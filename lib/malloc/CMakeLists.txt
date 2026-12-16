# libmalloc: the bash malloc (malloc.c with its tracing and statistics), or
# only the C alloca when bash uses the system malloc on a compiler without
# alloca.
if(BASH_MALLOC)
  set(_sources malloc.c trace.c stats.c table.c watch.c)
  if(NOT ac_cv_func_alloca_works)
    list(INSERT _sources 1 alloca.c)
  endif()
else()
  set(_sources alloca.c)
endif()
add_library(bash-malloc STATIC ${_sources})
set_target_properties(bash-malloc PROPERTIES OUTPUT_NAME malloc)
target_compile_definitions(bash-malloc PRIVATE SHELL RCHECK botch=programming_error)
target_include_directories(bash-malloc PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/lib" ${BASH_INTL_INCLUDES})
target_compile_options(bash-malloc PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_CFLAGS} ${MALLOC_DEBUG} ${STYLE_CFLAGS})
