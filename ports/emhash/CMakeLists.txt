cmake_minimum_required(VERSION 3.25)
project(emhash LANGUAGES NONE)

add_library(emhash INTERFACE)
target_include_directories(
    emhash SYSTEM INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
                            "$<INSTALL_INTERFACE:include/emhash>"
)

install(
    FILES hash_table5.hpp
          hash_table6.hpp
          hash_table7.hpp
          hash_table8.hpp
          hash_set2.hpp
          hash_set3.hpp
          hash_set4.hpp
          hash_set8.hpp
    DESTINATION include/emhash
)
install(TARGETS emhash EXPORT emhash-targets)
install(
    EXPORT emhash-targets
    FILE emhash-config.cmake
    NAMESPACE emhash::
    DESTINATION share/emhash
)
