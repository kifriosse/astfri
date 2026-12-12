add_library(astfri-python)

target_sources(astfri-python PRIVATE
    astfri-python/impl/ASTBuilder.cpp
    astfri-python/impl/Config.cpp
    astfri-python/impl/PythonRunner.hpp
    astfri-python/impl/PythonRunner.cpp
)

target_sources(astfri-python PUBLIC FILE_SET headers TYPE HEADERS
FILES
    astfri-python/ASTBuilder.hpp
    astfri-python/Config.hpp
)

target_include_directories(astfri-python PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(astfri-python PUBLIC
    astfri-core
    astfri-serialize
    rapidjson
)

target_link_libraries(astfri-python PRIVATE
    astfri-common
)

apply_common_properties(astfri-python)

if (ASTFRI_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
