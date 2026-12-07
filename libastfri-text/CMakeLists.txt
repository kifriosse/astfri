add_library(astfri-text)

target_sources(astfri-text PRIVATE
  astfri-text/impl/Config.cpp
  astfri-text/impl/BaseObjects.cpp
  astfri-text/impl/TextLibManager.cpp
  astfri-text/impl/pseudocode/HtmlBuilder.cpp
  astfri-text/impl/pseudocode/PlainTextBuilder.cpp
  astfri-text/impl/pseudocode/PseudocodeObjects.cpp
  astfri-text/impl/pseudocode/PseudoStmtVisitor.cpp
  astfri-text/impl/pseudocode/PseudoExprVisitor.cpp
  astfri-text/impl/pseudocode/PseudoTypeVisitor.cpp
)

target_sources(astfri-text PUBLIC FILE_SET headers TYPE HEADERS FILES
  astfri-text/impl/pseudocode/PseudocodeObjects.hpp
  astfri-text/impl/BaseObjects.hpp
  astfri-text/Config.hpp
  astfri-text/TextLibManager.hpp
)

target_include_directories(astfri-text PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(astfri-text PUBLIC astfri-core astfri-common rapidjson)

apply_common_properties(astfri-text)

if (ASTFRI_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()