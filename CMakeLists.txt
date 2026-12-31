cmake_minimum_required(VERSION 3.25)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")
include(desbordante_helpers)

list(APPEND DESBORDANTE_COMMON_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---- CMake Policies ----
if(POLICY CMP0167)
    # To search for the upstream BoostConfig.cmake. Added in version 3.30.
    cmake_policy(SET CMP0167 NEW)
endif()

if(POLICY CMP0144)
    # To use <PACKAGENAME>_ROOT variables. Added in version 3.27.
    cmake_policy(SET CMP0144 NEW)
endif()

if(POLICY CMP0175)
    # Don't allow invalid arguments of `add_custom_command()`. Added in version 3.31.
    cmake_policy(SET CMP0175 NEW)
endif()

# ---- Default flags ----
set(CMAKE_CXX_FLAGS_DEBUG_INIT "-O0")
set(CMAKE_CXX_FLAGS_RELEASE_INIT "-O3")

# ---- Project ----

project(
    Desbordante
    LANGUAGES CXX
    DESCRIPTION "Open-source data profiling tool"
)

# ---- Build Environment Validation ----

# In-source build validation
if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
    message(
        FATAL_ERROR
            "In-source builds not allowed. Please make a new directory (called a build directory) and run CMake from there."
    )
endif()

# Untested compiler notification
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|AppleClang|Clang)$")
    message(WARNING "This project has primarily been tested with GCC, LLVM Clang, and Apple Clang."
                    "Other compilers may not be fully supported."
    )
endif()

# --- Build Configuration Options ---

option(DESBORDANTE_BUILD_BENCHMARKS "Build benchmarks" OFF)
option(DESBORDANTE_BUILD_NATIVE "Build for host machine" ON)
option(DESBORDANTE_BUILD_TESTS "Build tests" ON)
# This option only takes effect if DESBORDANTE_BUILD_TESTS or DESBORDANTE_BUILD_BENCHMARKS is ON
option(DESBORDANTE_FETCH_DATASETS "Fetch datasets for tests or benchmarks" ON)
option(DESBORDANTE_GDB_SYMBOLS "Include debug information for use by GDB" OFF)
option(DESBORDANTE_CI_REDUCED_DEBUG_INFO "Use reduced debug info intended for CI builds" OFF)
option(DESBORDANTE_UNPACK_DATASETS "Unpack datasets" ON)
option(DESBORDANTE_USE_LTO "Build using interprocedural optimization" OFF)

set(DESBORDANTE_SANITIZERS
    ""
    CACHE STRING "Semicolon-separated list of sanitizers, possible values: ADDRESS, UB"
)
set(DESBORDANTE_LOG_LEVEL
    ""
    CACHE STRING "Set log level, possible values: TRACE, DEBUG, INFO, WARN, ERROR, CRITICAL"
)

set(DESBORDANTE_BINDINGS
    OFF
    CACHE STRING "Build Python bindings"
)
set_property(CACHE DESBORDANTE_BINDINGS PROPERTY STRINGS OFF BUILD INSTALL)

# By default select Debug build
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

if(NOT DESBORDANTE_SANITIZERS STREQUAL "" AND NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(WARNING "DESBORDANTE_SANITIZERS is ignored for CMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}. "
                    "Sanitizers are applied only in Debug builds."
    )
endif()

if(DESBORDANTE_SANITIZER)
    set(DESBORDANTE_SANITIZERS "${DESBORDANTE_SANITIZER}")
    message(DEPRECATION "DESBORDANTE_SANITIZER option is deprecated. "
                        "Consider using DESBORDANTE_SANITIZERS"
    )
endif()

foreach(SANITIZER IN LISTS DESBORDANTE_SANITIZERS)
    if(SANITIZER STREQUAL "ADDRESS")
        set(ASAN ON)
    elseif(SANITIZER STREQUAL "UB")
        set(UBSAN ON)
    else()
        message(FATAL_ERROR "Unknown sanitizer '${SANITIZER}', try cmake -LH")
    endif()
endforeach()

if(ASAN AND DESBORDANTE_BINDINGS)
    message(
        WARNING
            "ASan runtime must be linked with Python or manually preloaded with LD_PRELOAD=/usr/lib/libasan.so"
    )
endif()

# --- Setting CMake build variables ---

# Enable colored Ninja and compilers diagnostics
set(CMAKE_COLOR_DIAGNOSTICS ON)
# Enable dependency relaxation in phase of generation project files
set(CMAKE_OPTIMIZE_DEPENDENCIES ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/target")

# Set hidden visibility for object symbols for smaller and faster loading binaries
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN TRUE)

if(DESBORDANTE_BUILD_NATIVE)
    string(JOIN ";" BUILD_OPTS "${BUILD_OPTS}" "-march=native")
endif()

set(RELEASE_BUILD_OPTS ${BUILD_OPTS})
set(DEBUG_BUILD_OPTS "${BUILD_OPTS}")

if(DESBORDANTE_CI_REDUCED_DEBUG_INFO)
    set(DESBORDANTE_DEBUG_INFO_FLAG "-g1")
else()
    set(DESBORDANTE_DEBUG_INFO_FLAG "-g")
endif()

# Set common DEBUG build options
string(
    JOIN
    ";"
    DEBUG_BUILD_OPTS
    "${DEBUG_BUILD_OPTS}"
    "${DESBORDANTE_DEBUG_INFO_FLAG}"
    "-Wall"
    "-Wextra"
    "-Werror"
    "-fno-omit-frame-pointer"
    "-fno-optimize-sibling-calls"
)

# Workaround for Clang bug in versions 18 and above:
# See issue https://github.com/llvm/llvm-project/issues/76515
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL "18")
    message(WARNING "C++ compiler is Clang++-${CMAKE_CXX_COMPILER_VERSION}. "
                    "Suppressing deprecated declaration warnings. "
                    "Consider using another version of Clang."
    )
    list(APPEND DEBUG_BUILD_OPTS "-Wno-error=deprecated-declarations")
endif()

set(ENABLED_SANITIZERS "")
set(DISABLED_SANITIZERS "")

if(ASAN)
    # Set DEBUG build options specific for build with ASAN
    list(APPEND ENABLED_SANITIZERS "address")

    execute_process(COMMAND grep -q "Ubuntu" /etc/os-release RESULT_VARIABLE IS_UBUNTU)
    if(IS_UBUNTU EQUAL 0 AND CMAKE_CXX_FLAGS MATCHES "-stdlib=libc\\+\\+")
        # alloc-dealloc-mismatch generates false positives on boost exceptions
        # This applies only to Ubuntu package:
        # https://github.com/llvm/llvm-project/issues/59432
        message(
            WARNING
                "Running on Ubuntu with libc++. ASAN is broken in Ubuntu package with libc++15-19. If you are using \
                these versions of libc++, set ASAN_OPTIONS=alloc_dealloc_mismatch=0 to suppress alloc-dealloc-mismatch \
                check or consider using another distro or higher libc++ version for full ASAN coverage"
        )
    endif()
endif()

if(UBSAN)
    # Set DEBUG build options specific for build with UBSAN
    list(APPEND ENABLED_SANITIZERS "undefined" "float-divide-by-zero")
    # Remove this when CustomRandom gets fixed
    list(APPEND DISABLED_SANITIZERS "signed-integer-overflow" "shift")

    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_HOST_APPLE)
        # Limit some UB sanitizer checks to "src" directory on macOS when building with Clang,
        # because libraries (STL, googletest, boost, etc.) are somehow broken
        list(APPEND DEBUG_BUILD_OPTS
             "-fsanitize-ignorelist=${CMAKE_SOURCE_DIR}/ub_sanitizer_ignore_list.txt"
        )
    endif()
endif()

if(ENABLED_SANITIZERS OR DISABLED_SANITIZERS)
    # Fail tests on sanitizer error (this is default behavior for ASAN, but it won't hurt)
    list(APPEND SANITIZERS_OPT "-fno-sanitize-recover=all")

    if(ENABLED_SANITIZERS)
        list(JOIN ENABLED_SANITIZERS "," ENABLED_SANITIZERS_OPT)
        message(STATUS "Building with sanitizers: ${ENABLED_SANITIZERS_OPT}")
        list(APPEND SANITIZERS_OPT "-fsanitize=${ENABLED_SANITIZERS_OPT}")
    endif()
    if(DISABLED_SANITIZERS)
        list(JOIN DISABLED_SANITIZERS "," DISABLED_SANITIZERS_OPT)
        message(STATUS "Building without sanitizers: ${DISABLED_SANITIZERS_OPT}")
        list(APPEND SANITIZERS_OPT "-fno-sanitize=${DISABLED_SANITIZERS_OPT}")
    endif()

    # Use of -Werror is discouraged with sanitizers
    # See https://gcc.gnu.org/onlinedocs/gcc/Instrumentation-Options.html#index-fsanitize_003dbuiltin
    list(APPEND DEBUG_BUILD_OPTS "${SANITIZERS_OPT}" "-Wno-error")
    list(APPEND DEBUG_LINK_OPTS "${SANITIZERS_OPT}")
endif()

if(DESBORDANTE_GDB_SYMBOLS)
    add_compile_options(-ggdb3)
endif()

add_compile_options("$<$<CONFIG:Debug>:${DEBUG_BUILD_OPTS}>")
add_link_options("$<$<CONFIG:Debug>:${DEBUG_LINK_OPTS}>")

add_compile_options("$<$<CONFIG:Release>:${RELEASE_BUILD_OPTS}>")

if(DESBORDANTE_USE_LTO)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

if(DESBORDANTE_BINDINGS)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

# --- Dependencies installation ---

include(desbordante_deps)

# --- Core Project Structure and Module Setup ---

add_subdirectory("src/core")

# --- Optional Modules Setup ---

# Configure tests
if(DESBORDANTE_BUILD_TESTS)
    enable_testing()
endif()

if(DESBORDANTE_BUILD_TESTS OR DESBORDANTE_BUILD_BENCHMARKS)
    # Configure the datasets required for tests and benchmarks (downloaded from desbordante-data)
    add_subdirectory("datasets")
    add_subdirectory("src/tests")
endif()

# Configure Python bindings
if(DESBORDANTE_BINDINGS)
    add_subdirectory("src/python_bindings")
endif()
