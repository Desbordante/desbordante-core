add_subdirectory(faida)
add_subdirectory(ind_verifier)
add_subdirectory(mind)
add_subdirectory(spider)
add_subdirectory(aind_metric)

set(NAME ind)
desbordante_add_lib(NAME OBJECT)
target_sources(${NAME} PRIVATE ind.cpp ind_algorithm.cpp)
target_link_libraries(
    ${NAME}
    PUBLIC ${DESBORDANTE_PREFIX}::config
    PRIVATE ${DESBORDANTE_PREFIX}::model::table ${DESBORDANTE_PREFIX}::algos
            ${DESBORDANTE_PREFIX}::util Boost::headers
)
