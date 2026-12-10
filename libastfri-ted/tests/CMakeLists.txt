add_executable(astfri-ted-tests)

target_sources(astfri-ted-tests PRIVATE
  Main.cpp
  TedIndexBuilderTest.cpp
  LabeledTreeTedTest.cpp
)

target_link_libraries(astfri-ted-tests PRIVATE astfri-ted Catch2)

# tests on real source code need the C++ frontend
if (ASTFRI_BUILD_IN_CPP)
  target_sources(astfri-ted-tests PRIVATE CppSourceTedTest.cpp)
  target_link_libraries(astfri-ted-tests PRIVATE astfri-cpp)
endif()

apply_common_properties(astfri-ted-tests)
