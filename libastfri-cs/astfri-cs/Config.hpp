#ifndef CSHARP_CONFIG_HPP
#define CSHARP_CONFIG_HPP

#include <astfri/impl/Concepts.hpp>

#include <astfri-cs/SDKProfile.hpp>

#include <rapidjson/document.h>

#include <vector>

namespace astfri::csharp {

struct Config {
    SDKProfile profile = SDKProfile::None;
    std::vector<std::filesystem::path> m_externalTypeSources{};

private:
    Config() = default;
    explicit Config(const rapidjson::Value& json);
    explicit Config(const std::filesystem::path& path);
    Config(int argc, char* argv[]);

public:
    Config(const Config& other)                = default;
    Config(Config&& other) noexcept            = default;
    Config& operator=(const Config& other)     = default;
    Config& operator=(Config&& other) noexcept = default;

public:
    static Config create_from_json(const rapidjson::Value& json);
    static Config create_from_json(const std::filesystem::path& path);
    static Config create_default();
    static Config create_from_args(int argc, char* argv[]);

public:
    void write_json(rapidjson::Value& out, rapidjson::Document::AllocatorType& alloc) const;
    void write_json(const std::filesystem::path& path) const;
};

static_assert(astfri::detail::IsConfig<astfri::csharp::Config, rapidjson::Value>);

} // namespace astfri::csharp

#endif // CSHARP_CONFIG_HPP
