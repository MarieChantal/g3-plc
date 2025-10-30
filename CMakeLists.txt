check_include_file_cxx(stdint.h HAVE_STDINT_H)
if(HAVE_STDINT_H)
    add_definitions(-DHAVE_STDINT_H)
endif()

set(examples_as_tests_sources)
if(${ENABLE_EXAMPLES})
    set(examples_as_tests_sources
        #test/g3-plc-examples-test-suite.cc
        )
endif()

set(source_files
  model/g3-plc.cc
  helper/g3-plc-helper.cc
)

set(header_files
  model/g3-plc.h
  helper/g3-plc-helper.h
)

build_lib(
    LIBNAME g3-plc
    SOURCE_FILES ${source_files}
    HEADER_FILES ${header_files}
    LIBRARIES_TO_LINK
        ${libapplications}
        ${libaodv} # Network Layer (AODV)
        ${libsixlowpan} # Transport Layer (UDP) & Network Layer (IPv6) & IPv6 Adaptation Layer (6LoWPAN)
        ${liblr-wpan} # Data Link Layer (802.15.4)
        ${libplc} # PHY Layer (OFDM CENELEC A Band)
    TEST_SOURCES test/g3-plc-test-suite.cc
                 ${examples_as_tests_sources}
)
