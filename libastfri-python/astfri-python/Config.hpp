#ifndef ASTFRI_PYTHON_CONFIG_HPP
#define ASTFRI_PYTHON_CONFIG_HPP

#include <astfri/impl/Concepts.hpp>

#include <rapidjson/document.h>

#include <filesystem>

namespace astfri::python {

struct Config {
public:
    static Config create_default();
    static Config create_from_args(int argc, char* argv[]);
    static Config create_from_json(const rapidjson::Value& node);
    static Config create_from_json(const std::filesystem::path& path);

    Config(const Config& other)                = default;
    Config(Config&& other) noexcept            = default;
    Config& operator=(const Config& other)     = default;
    Config& operator=(Config&& other) noexcept = default;

    void write_json(const std::filesystem::path& path) const;

    const std::filesystem::path& get_python_path() const noexcept;
    void set_python_path(const std::filesystem::path& path);

private:
    Config()                           = default;

    std::filesystem::path m_pythonPath = "python3";
};

static_assert(astfri::detail::IsConfig<astfri::python::Config, rapidjson::Value>);
} // namespace astfri::python

#endif
