#include <astfri-python/ASTBuilder.hpp>
#include <astfri-uml/UMLLibWrapper.hpp>

#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Provide path to a file with Python source code.\n";
        return 1;
    }
    auto astBuilder = astfri::python::ASTBuilder::create(astfri::python::Config::create_default());
    auto tu         = astBuilder.load_file(std::string(argv[1]));
    auto config     = astfri::uml::Config::create_default();
    astfri::uml::PlantUMLOutputter plantUMLOut;
    astfri::uml::UMLLibWrapper umlLib;
    umlLib.init(config, plantUMLOut);
    umlLib.run(tu);
    return 0;
}
