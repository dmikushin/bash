# libsh: the shell's portability and utility functions, with the replacements
# for what the C library lacks (configure's LIBOBJS).
set(BASH_SH_SOURCES
  clktck.c clock.c getenv.c oslib.c setlinebuf.c strnlen.c
  itos.c zread.c zwrite.c shtty.c shmatch.c eaccess.c
  netconn.c netopen.c timeval.c makepath.c pathcanon.c
  pathphys.c tmpfile.c stringlist.c stringvec.c spell.c shquote.c
  strtrans.c snprintf.c fmtulong.c
  fmtullong.c fmtumax.c zcatfd.c zmapfd.c wcsdup.c
  fpurge.c zgetline.c mbscmp.c mbsncmp.c uconvert.c ufuncs.c casemod.c
  input_avail.c mbscasecmp.c fnxform.c unicode.c shmbchar.c strvis.c
  strscpy.c anonfile.c
  utf8.c random.c gettimeofday.c timers.c wcsnwidth.c strftime.c)
list(REMOVE_DUPLICATES BASH_LIBOBJS)
foreach(_object IN LISTS BASH_LIBOBJS)
  list(APPEND BASH_SH_SOURCES ${_object}.c)
endforeach()
bash_cxx(${BASH_SH_SOURCES})
add_library(bash-sh STATIC ${BASH_SH_SOURCES})
set_target_properties(bash-sh PROPERTIES OUTPUT_NAME sh)
target_compile_definitions(bash-sh PRIVATE SHELL)
target_include_directories(bash-sh PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/lib" "${PROJECT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}"
 )
target_compile_options(bash-sh PRIVATE ${BASH_PROFILE_FLAGS} ${LOCAL_CFLAGS} ${STYLE_CFLAGS} ${DEBUG})
bash_proof_clone(bash-proof-sh bash-sh)
