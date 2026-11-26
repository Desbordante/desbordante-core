include_guard(GLOBAL)

find_package(spdlog CONFIG REQUIRED)
find_package(emhash CONFIG REQUIRED)
find_package(magic_enum CONFIG REQUIRED)

# Set log level based on user input or build type
target_compile_definitions(
    spdlog::spdlog_header_only
    INTERFACE
        $<$<BOOL:${DESBORDANTE_LOG_LEVEL}>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_${DESBORDANTE_LOG_LEVEL}>
        $<$<AND:$<NOT:$<BOOL:${DESBORDANTE_LOG_LEVEL}>>,$<CONFIG:Debug>>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_DEBUG>
        $<$<AND:$<NOT:$<BOOL:${DESBORDANTE_LOG_LEVEL}>>,$<NOT:$<CONFIG:Debug>>>:SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_INFO>
)

if(DESBORDANTE_BUILD_TESTS)
    find_package(GTest CONFIG REQUIRED)
endif()

set(boost_libraries container thread graph)
if(DESBORDANTE_BUILD_BENCHMARKS)
    list(APPEND boost_libraries json program_options)
endif()

find_package(Boost 1.85.0 CONFIG REQUIRED COMPONENTS ${boost_libraries})
