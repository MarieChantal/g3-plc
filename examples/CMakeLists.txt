# build_lib_example(
#     NAME g3-plc-example
#     SOURCE_FILES g3-plc-example.cc
#     LIBRARIES_TO_LINK ${libg3-plc}
# )


build_lib_example(
  NAME g3-simple-udp
  SOURCE_FILES g3-simple-udp.cc
  LIBRARIES_TO_LINK ${g3-plc}
)