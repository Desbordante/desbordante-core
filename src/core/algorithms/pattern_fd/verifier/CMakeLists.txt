set(NAME pattern_fd.verifier)
desbordante_add_lib(NAME)
target_sources(${NAME} PRIVATE pattern_fd_verifier.cpp pattern_fd_stats_calculator.cpp)
target_link_libraries(
    ${NAME}
    PUBLIC ${DESBORDANTE_PREFIX}::config ${DESBORDANTE_PREFIX}::pattern_fd::model
    PRIVATE ${DESBORDANTE_PREFIX}::algos ${DESBORDANTE_PREFIX}::model::table Boost::headers
)
