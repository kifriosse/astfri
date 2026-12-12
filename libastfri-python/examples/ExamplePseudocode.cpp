#include <astfri-python/ASTBuilder.hpp>
#include <astfri-text/TextLibManager.hpp>

#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Provide path to a file with Python source code.\n";
        return 1;
    }
    auto astBuilder = astfri::python::ASTBuilder::create(astfri::python::Config::create_default());
    auto translationUnit = astBuilder.load_file(std::string(argv[1]));
    astfri::text::TextLibManager visitor;
    visitor.process_and_export_ast(translationUnit, &std::cout);
    return 0;
}
