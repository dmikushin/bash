# libtz: the vendored tzcode, reduced to the per-instance timezone_t API
# (designed for DESIGN.md 6, time zone row; see README.md).
set(BASH_TZ_SOURCES localtime.c)
bash_cxx(${BASH_TZ_SOURCES})
add_library(bash-tz STATIC ${BASH_TZ_SOURCES})
target_compile_definitions(bash-tz PRIVATE HAVE__GENERIC=0)
target_include_directories(bash-tz PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(bash-tz PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG})
bash_proof_clone(bash-proof-tz bash-tz)
