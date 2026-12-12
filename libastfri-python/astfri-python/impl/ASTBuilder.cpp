#include <astfri/impl/StmtDef.hpp>

#include <astfri-python/ASTBuilder.hpp>
#include <astfri-python/impl/PythonRunner.hpp>
#include <astfri-serialize/AstFriDeSerializer.hpp>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace astfri::python {

namespace {
struct TmpFile {
    explicit TmpFile(std::string_view extension) {
        // generate unique filename to avoid collisions
        std::random_device rd;
        std::mt19937_64 gen(rd());
        std::uniform_int_distribution<uint64_t> dist;

        // try find a unique file name inside tempPath
        for (int i = 0; i < 100; i++) {
            auto candidate = std::filesystem::temp_directory_path()
                           / ("script_" + std::to_string(dist(gen)) + std::string(extension));
            if (! std::filesystem::exists(candidate)) {
                this->m_tempPath = candidate;
                break;
            }
        }
        if (this->m_tempPath.empty()) {
            throw std::runtime_error("Failed to generate a unique temporary file path.");
        }
    }

    ~TmpFile() noexcept {
        if (! this->m_tempPath.empty()) {
            std::error_code ec;
            std::filesystem::remove(this->m_tempPath, ec);
        }
    }

    TmpFile(const TmpFile&)            = delete;

    TmpFile& operator=(const TmpFile&) = delete;

    const std::filesystem::path& path() const noexcept {
        return this->m_tempPath;
    }

private:
    std::filesystem::path m_tempPath;
};

astfri::TranslationUnit deserialize_translation_unit(std::string_view json) {

    TmpFile tmpFile(".json");
    {
        std::ofstream out(tmpFile.path());
        if (! out) {
            throw std::runtime_error("Failed to open temporary file for writing.");
        }
        out << json;
    }

    auto deserialized = AstFriDeSerializer::get_instance().deserialize(tmpFile.path().string());
    auto root         = astfri::as<astfri::TranslationUnit>(deserialized);
    if (! root) {
        throw std::runtime_error("Could not deserialize file into TranslationUnit.");
    }
    return *root;
}
} // namespace

ASTBuilder::ASTBuilder(Config config) :
    m_config(std::move(config)) {
}

ASTBuilder ASTBuilder::create(Config config) {
    return ASTBuilder(std::move(config));
}

std::string_view ASTBuilder::version() {
    return ASTFRI_VERSION;
}

astfri::TranslationUnit ASTBuilder::load_file(std::istream& ist) {
    TmpFile tmpFile(".py");
    {
        std::ofstream out(tmpFile.path());
        if (! out) {
            throw std::runtime_error("Failed to open temporary file for writing.");
        }
        out << ist.rdbuf();
    }

    return this->load_file(tmpFile.path());
}

astfri::TranslationUnit ASTBuilder::load_file(const std::filesystem::path& path) {
    // parse python file
    auto result = run_parser(this->m_config, {"--file", path.string()});
    return deserialize_translation_unit(result);
}

std::vector<astfri::TranslationUnit> ASTBuilder::load_project(const std::filesystem::path& path) {
    auto result = run_parser(this->m_config, {"--project", path.string()});
    // astfri-serialize can work with only single TranslationUnit
    // so we need to deserialize result into multiple TranslationUnit nodes and deserialize it
    rapidjson::Document doc;
    doc.Parse(result.c_str(), result.size());
    if (doc.HasParseError()) {
        throw std::runtime_error("Could not parse project.");
    }
    if (! doc.IsArray()) {
        throw std::runtime_error("load project expected list of translation units");
    }

    std::vector<astfri::TranslationUnit> units;
    units.reserve(doc.Size());

    for (const auto& elem : doc.GetArray()) {
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        elem.Accept(writer);
        auto tu
            = deserialize_translation_unit(std::string_view(buffer.GetString(), buffer.GetSize()));
        units.push_back(std::move(tu));
    }
    return units;
}

} // namespace astfri::python
