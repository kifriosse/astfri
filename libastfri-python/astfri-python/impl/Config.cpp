#include <astfri-common/RapidjsonUtils.hpp>
#include <astfri-python/Config.hpp>

#include <rapidjson/document.h>

#include <filesystem>
#include <stdexcept>
#include <string_view>

namespace astfri::python {
namespace {
constexpr std::string_view pythonPathKey = "pythonPath";
}

Config Config::create_default() {
    return Config{};
}

Config Config::create_from_args(int argc, char** argv) {
    (void)argc;
    (void)argv;
    throw std::logic_error("create_from_args: Not implemented yet!");
}

Config Config::create_from_json(const rapidjson::Value& node) {
    Config config;
    config.m_pythonPath = common::get_string(node, pythonPathKey);
    return config;
}

Config Config::create_from_json(const std::filesystem::path& path) {
    return create_from_json(astfri::common::read_document(path));
}

void Config::write_json(const std::filesystem::path& path) const {
    auto document = common::create_document();
    common::add_string(document, document.GetAllocator(), pythonPathKey, m_pythonPath.string());
    common::write_document(path, document);
}

const std::filesystem::path& Config::get_python_path() const noexcept {
    return this->m_pythonPath;
}

void Config::set_python_path(const std::filesystem::path& path) {
    this->m_pythonPath = path;
}
} // namespace astfri::python
