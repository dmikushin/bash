# Regenerating the documentation: `cmake --build . --target doc` (with the
# narrower targets doc-info, doc-text, doc-html, doc-ps, doc-pdf, doc-dvi).
# The distribution carries all of these already built; installation installs
# those. The tools are found only when a target is asked for: groff for the
# manual pages, makeinfo and texi2dvi for the reference manual, gs and dvips
# for PostScript and PDF.

set(_texinputs "${PROJECT_SOURCE_DIR}/lib/readline/doc")
set(_bashref_files
  "${CMAKE_CURRENT_SOURCE_DIR}/bashref.texi" "${CMAKE_CURRENT_SOURCE_DIR}/fdl.texi"
  "${CMAKE_CURRENT_SOURCE_DIR}/version.texi"
  "${_texinputs}/hsuser.texi" "${_texinputs}/rluser.texi")
set(BASH_PAPERSIZE letter CACHE STRING "paper size of the PostScript and PDF documents (letter, a4)")
set(BASH_PSDPI 600 CACHE STRING "dvips resolution")

find_program(BASH_GROFF groff)
find_program(BASH_MAKEINFO makeinfo)
find_program(BASH_DVIPS dvips)
find_program(BASH_GS gs)
set(_texi2dvi "${PROJECT_SOURCE_DIR}/support/texi2dvi")
set(_nroff ${BASH_GROFF} -Tascii -P -c)
set(_env ${CMAKE_COMMAND} -E env "TEXINPUTS=.:${_texinputs}:$ENV{TEXINPUTS}")

foreach(_list _info _text _html _ps _pdf _dvi)
  set(${_list} "")
endforeach()

# The reference manual.
add_custom_command(OUTPUT bashref.info
  COMMAND ${BASH_MAKEINFO} --no-split -I${_texinputs} "${CMAKE_CURRENT_SOURCE_DIR}/bashref.texi"
  DEPENDS ${_bashref_files})
add_custom_command(OUTPUT bash.info
  COMMAND ${BASH_MAKEINFO} -o bash.info --no-split -I${_texinputs} "${CMAKE_CURRENT_SOURCE_DIR}/bashref.texi"
  DEPENDS ${_bashref_files})
add_custom_command(OUTPUT bashref.html
  COMMAND ${BASH_MAKEINFO} --html --no-split -I${_texinputs} "${CMAKE_CURRENT_SOURCE_DIR}/bashref.texi"
  DEPENDS ${_bashref_files})
add_custom_command(OUTPUT bashref.dvi
  COMMAND ${_env} sh "${_texi2dvi}" "${CMAKE_CURRENT_SOURCE_DIR}/bashref.texi"
  DEPENDS ${_bashref_files})
add_custom_command(OUTPUT bashref.ps
  COMMAND ${BASH_DVIPS} -D ${BASH_PSDPI} -t ${BASH_PAPERSIZE} -o bashref.ps bashref.dvi
  DEPENDS bashref.dvi)
add_custom_command(OUTPUT bashref.pdf
  COMMAND ${_env} sh "${_texi2dvi}" --pdf "${CMAKE_CURRENT_SOURCE_DIR}/bashref.texi"
  DEPENDS ${_bashref_files})
list(APPEND _info bashref.info bash.info)
list(APPEND _html bashref.html)
list(APPEND _dvi bashref.dvi)
list(APPEND _ps bashref.ps)
list(APPEND _pdf bashref.pdf)

# The manual pages: text (.0), PostScript, PDF, and bash.html through
# man2html.
foreach(_page bash bashbug builtins rbash)
  set(_src "${CMAKE_CURRENT_SOURCE_DIR}/${_page}.1")
  add_custom_command(OUTPUT ${_page}.0
    COMMAND ${_nroff} -I${CMAKE_CURRENT_SOURCE_DIR} -man "${_src}" > ${_page}.0
    DEPENDS "${_src}")
  list(APPEND _text ${_page}.0)
endforeach()
foreach(_page bash bashbug builtins rbash)
  set(_src "${CMAKE_CURRENT_SOURCE_DIR}/${_page}.1")
  add_custom_command(OUTPUT ${_page}.ps
    COMMAND ${BASH_GROFF} -I${CMAKE_CURRENT_SOURCE_DIR} -man "${_src}" > ${_page}.ps
    DEPENDS "${_src}")
endforeach()
list(APPEND _ps bash.ps)
foreach(_page bash builtins rbash)
  set(_src "${CMAKE_CURRENT_SOURCE_DIR}/${_page}.1")
  add_custom_command(OUTPUT ${_page}.pdf
    COMMAND ${BASH_GROFF} -I${CMAKE_CURRENT_SOURCE_DIR} -man -T pdf "${_src}" > ${_page}.pdf
    DEPENDS "${_src}")
  list(APPEND _pdf ${_page}.pdf)
endforeach()
add_custom_command(OUTPUT bash.html
  COMMAND $<TARGET_FILE:bash-man2html> "${CMAKE_CURRENT_SOURCE_DIR}/bash.1"
    | sh "${CMAKE_CURRENT_SOURCE_DIR}/htmlpost.sh" > bash.html
  DEPENDS bash-man2html "${CMAKE_CURRENT_SOURCE_DIR}/bash.1" htmlpost.sh)
list(APPEND _html bash.html)

# The papers.
add_custom_command(OUTPUT article.ps
  COMMAND ${BASH_GROFF} -ms "${CMAKE_CURRENT_SOURCE_DIR}/article.ms" > article.ps
  DEPENDS article.ms)
foreach(_paper article rose94)
  if(_paper STREQUAL "article")
    set(_input article.ps)
  else()
    set(_input "${CMAKE_CURRENT_SOURCE_DIR}/rose94.ps")
  endif()
  add_custom_command(OUTPUT ${_paper}.pdf
    COMMAND ${BASH_GS} -sPAPERSIZE=${BASH_PAPERSIZE} -sDEVICE=pdfwrite -dNOPAUSE -dBATCH
      -sOutputFile=${_paper}.pdf "${_input}"
    DEPENDS "${_input}")
  list(APPEND _pdf ${_paper}.pdf)
endforeach()
list(APPEND _ps article.ps)

add_custom_target(doc-info DEPENDS ${_info})
add_custom_target(doc-text DEPENDS ${_text})
add_custom_target(doc-html DEPENDS ${_html})
add_custom_target(doc-ps DEPENDS ${_ps})
add_custom_target(doc-pdf DEPENDS ${_pdf})
add_custom_target(doc-dvi DEPENDS ${_dvi})
add_custom_target(doc)
add_dependencies(doc doc-info doc-dvi doc-text doc-html doc-pdf)
