set(NAME rfd.verifier)

desbordante_add_lib(NAME)

target_sources(${NAME} PRIVATE rfd_verifier.cpp)

target_link_libraries(
    ${NAME}
    PUBLIC ${DESBORDANTE_PREFIX}::algos ${DESBORDANTE_PREFIX}::config
           ${DESBORDANTE_PREFIX}::model::table ${DESBORDANTE_PREFIX}::rfd
    PRIVATE Boost::headers
)
