add_library(astfri-ted)

target_sources(astfri-ted PRIVATE
  astfri-ted/impl/index/TedIndex.cpp
  astfri-ted/impl/distance/ZhangShasha.cpp
  astfri-ted/impl/Config.cpp
  astfri-ted/impl/distance/NodeComparator.cpp
  astfri-ted/impl/index/TedIndexBuilder.cpp
  astfri-ted/impl/index/PostOrderVisitorAdapter.cpp
  astfri-ted/impl/Ted.cpp
)

target_sources(astfri-ted
  PUBLIC FILE_SET headers
    TYPE HEADERS
    FILES
      astfri-ted/Ted.hpp
      astfri-ted/Config.hpp

      astfri-ted/impl/index/TedIndex.hpp
      astfri-ted/impl/AttributeConfig.hpp
      astfri-ted/impl/distance/NodeComparator.hpp
      astfri-ted/impl/index/TedIndexBuilder.hpp
      astfri-ted/impl/index/PostOrderVisitorAdapter.hpp
      astfri-ted/impl/Costs.hpp
      astfri-ted/impl/distance/ZhangShasha.hpp
) 

target_include_directories(astfri-ted PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(astfri-ted PUBLIC astfri-core astfri-common rapidjson)

apply_common_properties(astfri-ted)

if (ASTFRI_BUILD_TESTS)
  add_subdirectory(tests)
endif()