add_subdirectory(ga_rfd)
add_subdirectory(rfd_verifier)

set(NAME rfd)
desbordante_add_lib(NAME)

target_sources(${NAME} PRIVATE rfd.cpp distance_metric.cpp)

target_link_libraries(
    ${NAME}
    PUBLIC ${DESBORDANTE_PREFIX}::util
    PRIVATE ${DESBORDANTE_PREFIX}::algos ${DESBORDANTE_PREFIX}::config
            ${DESBORDANTE_PREFIX}::model::table ${DESBORDANTE_PREFIX}::model::types Boost::headers
)
