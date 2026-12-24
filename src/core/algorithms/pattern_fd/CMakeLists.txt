add_subdirectory(verifier)

set(NAME pattern_fd.parser)
desbordante_add_lib(NAME)
target_sources(${NAME} PRIVATE parser/pattern_parser.cpp)

set(NAME pattern_fd.validation)
desbordante_add_lib(NAME)
target_sources(
    ${NAME} PRIVATE validation/capture_validation.cpp validation/delay.cpp
                    validation/functionality.cpp validation/pattern_transducer.cpp
)
target_link_libraries(${NAME} PRIVATE ${DESBORDANTE_PREFIX}::pattern_fd::parser)

set(NAME pattern_fd.model)
desbordante_add_lib(NAME)
target_sources(
    ${NAME} PRIVATE model/compiled_pattern.cpp model/pattern.cpp model/pattern_fd.cpp
                    model/pattern_translator.cpp
)
target_link_libraries(
    ${NAME}
    PUBLIC Boost::headers
    PRIVATE ${DESBORDANTE_PREFIX}::pattern_fd::parser ${DESBORDANTE_PREFIX}::pattern_fd::validation
)
