add_executable(astfri-core-tests)

target_sources(astfri-core-tests PRIVATE
  Main.cpp
  ExprFactoryTest.cpp
  StmtFactoryTest.cpp
  TypeFactoryTest.cpp
  TypeInfoTest.cpp
  OptPtrTest.cpp
  PtrTest.cpp
  ReqPtrTest.cpp
  TypeInfoTest.cpp
)

target_link_libraries(astfri-core-tests PRIVATE astfri-core Catch2)

apply_common_properties(astfri-core-tests)
