add_executable(astfri-python-example-pseudocode)

target_sources(astfri-python-example-pseudocode PRIVATE ExamplePseudocode.cpp)

target_link_libraries(astfri-python-example-pseudocode PRIVATE astfri-python astfri-text)

apply_common_properties(astfri-python-example-pseudocode)


add_executable(astfri-python-example-uml)

target_sources(astfri-python-example-uml PRIVATE ExampleUml.cpp)

target_link_libraries(astfri-python-example-uml PRIVATE astfri-python astfri-uml)

apply_common_properties(astfri-python-example-uml)
