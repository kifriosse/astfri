#include <astfri-python/impl/PythonRunner.hpp>

#include <array>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

#ifndef _WIN32
#    include <sys/wait.h>
#endif
#ifdef _WIN32
#    define popen _popen
#    define pclose _pclose
#endif

namespace astfri::python {
namespace {

std::string quote_arg(std::string_view arg) {
#ifdef _WIN32
    std::string out = "\"";
    for (char c : arg) {
        if (c == '"') {
            out += "\\\"";
        }
        else {
            out += c;
        }
    }
    out += '"';
    return out;
#else
    std::string out = "'";
    for (char c : arg) {
        if (c == '\'') {
            out += "'\\''";
        }
        else {
            out += c;
        }
    }
    out += '\'';
    return out;
#endif
}

} // namespace

std::string run_parser(const Config& config, const std::vector<std::string>& args) {

    std::string command = quote_arg(config.get_python_path().string());
    command += " -m astfri_python";
    for (const std::string& arg : args) {
        command += ' ';
        command += quote_arg(arg);
    }

    std::array<char, 256> buffer;
    std::string result;
    int exitCode     = 0;

    auto pipeDeleter = [&exitCode](FILE* f) {
        if (f) {
            exitCode = pclose(f);
        }
    };

    {
        std::unique_ptr<FILE, decltype(pipeDeleter)> pipe(popen(command.c_str(), "r"), pipeDeleter);
        if (! pipe) {
            throw std::runtime_error("Could not open popen()");
        }

        while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr) {
            result += buffer.data();
        }
    }

#ifndef _WIN32
    if (WIFEXITED(exitCode)) {
        exitCode = WEXITSTATUS(exitCode);
    }
#endif
    if (exitCode != 0) {
        throw std::runtime_error(
            "Script ended with error (code " + std::to_string(exitCode) + "):\n" + result
        );
    }

    return result;
}
} // namespace astfri::python
