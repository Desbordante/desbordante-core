set(NAME dc.adc_verifier)
desbordante_add_lib(NAME)
target_sources(
    ${NAME}
    PRIVATE adc_verifier.cpp
    PUBLIC FILE_SET HEADERS BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
)
target_link_libraries(
    ${NAME}
    PRIVATE ${DESBORDANTE_PREFIX}::model::table
            ${DESBORDANTE_PREFIX}::model::types
            ${DESBORDANTE_PREFIX}::dc::model
            ${DESBORDANTE_PREFIX}::dc::parser
            ${DESBORDANTE_PREFIX}::dc::dc_verifier
            spdlog::spdlog_header_only
            Boost::headers
            magic_enum::magic_enum
)
