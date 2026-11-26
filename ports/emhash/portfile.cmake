vcpkg_from_github(
    OUT_SOURCE_PATH
    SOURCE_PATH
    REPO
    ktprime/emhash
    REF
    5f327039a2776f38910e600889acf924a2d99ea3
    SHA512
    04e802b5cc6e99d719d03276246f3879a0b212f35b34b4a7fd94b64994f072a1c31f5905dedac2cac5585246ebf59de0d51d7ab4694324a5c292c7f7060d45ca
)

# Upstream's CMake project builds benchmarks, not an installable header library.
file(COPY "${CMAKE_CURRENT_LIST_DIR}/CMakeLists.txt" DESTINATION "${SOURCE_PATH}")
vcpkg_cmake_configure(SOURCE_PATH "${SOURCE_PATH}")
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH "share/emhash")
file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
