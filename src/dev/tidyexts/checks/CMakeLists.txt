target_sources(
    ${NAME}
    PRIVATE makeauto.cpp
            whilenotfor.cpp
            explicitcapture.cpp
            prohibitat.cpp
            bitset.cpp
            noheadernamespaceimports.cpp
            projectincludepath.cpp
            loggingformat.cpp
)
add_subdirectory(pybind)
