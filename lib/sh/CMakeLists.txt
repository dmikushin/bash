# libsh: the shell's portability and utility functions, with the replacements
# for what the C library lacks (configure's LIBOBJS).
add_library(sh STATIC
  clktck.c clock.c getenv.c oslib.c setlinebuf.c strnlen.c
  itos.c zread.c zwrite.c shtty.c shmatch.c eaccess.c
  netconn.c netopen.c timeval.c makepath.c pathcanon.c
  pathphys.c tmpfile.c stringlist.c stringvec.c spell.c shquote.c
  strtrans.c snprintf.c mailstat.c fmtulong.c
  fmtullong.c fmtumax.c zcatfd.c zmapfd.c winsize.c wcsdup.c
  fpurge.c zgetline.c mbscmp.c mbsncmp.c uconvert.c ufuncs.c casemod.c
  input_avail.c mbscasecmp.c fnxform.c unicode.c shmbchar.c strvis.c
  strscpy.c anonfile.c compat.c
  utf8.c random.c gettimeofday.c timers.c wcsnwidth.c)
list(REMOVE_DUPLICATES BASH_LIBOBJS)
foreach(_object IN LISTS BASH_LIBOBJS)
  target_sources(sh PRIVATE ${_object}.c)
endforeach()
target_compile_definitions(sh PRIVATE SHELL)
target_include_directories(sh PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}"
  "${PROJECT_SOURCE_DIR}/lib" "${PROJECT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}"
  ${BASH_INTL_INCLUDES})
target_compile_options(sh PRIVATE ${STYLE_CFLAGS} ${DEBUG})
