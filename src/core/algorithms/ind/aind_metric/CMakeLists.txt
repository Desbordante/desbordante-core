set(NAME ind.aind_metric)
desbordante_add_lib(NAME)
target_sources(${NAME} PRIVATE
    aind_metric_calculator.cpp
)
target_link_libraries(
    ${NAME}
    PUBLIC ${DESBORDANTE_PREFIX}::config
    PRIVATE ${DESBORDANTE_PREFIX}::model::table
            ${DESBORDANTE_PREFIX}::util
)
