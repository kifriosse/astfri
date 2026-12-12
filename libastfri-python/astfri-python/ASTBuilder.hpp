#ifndef ASTFRI_PYTHON_ASTBUILDER_HPP
#define ASTFRI_PYTHON_ASTBUILDER_HPP

#include <astfri/impl/Concepts.hpp>
#include <astfri/impl/StmtDef.hpp>

#include <astfri-python/Config.hpp>

#include <rapidjson/document.h>

#include <filesystem>
#include <istream>
#include <string_view>
#include <vector>

namespace astfri::python {
class ASTBuilder {
public:
    static ASTBuilder create(astfri::python::Config config);

    static std::string_view version();

    astfri::TranslationUnit load_file(std::istream& ist);
    astfri::TranslationUnit load_file(const std::filesystem::path& path);

    std::vector<astfri::TranslationUnit> load_project(const std::filesystem::path& path);

private:
    explicit ASTBuilder(astfri::python::Config config);
    ASTBuilder()                                   = delete;
    ASTBuilder(const ASTBuilder& other)            = delete;
    ASTBuilder(ASTBuilder&& other)                 = delete;
    ASTBuilder& operator=(const ASTBuilder& other) = delete;
    ASTBuilder& operator=(ASTBuilder&& other)      = delete;

    astfri::python::Config m_config;
};

static_assert(astfri::detail::IsInputLib<ASTBuilder, astfri::python::Config, rapidjson::Value>);
} // namespace astfri::python

#endif
