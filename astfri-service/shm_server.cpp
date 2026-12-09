#include "shm_server.hpp"

#include "exit_codes.hpp"
#include "input.hpp"
#include "output.hpp"
#include "shm_header.hpp"

#include <llvm/Support/FileSystem.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <format>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>

namespace astfri::service {

namespace {

bool check_size_read(std::error_code size_error, const std::filesystem::path& shared_memory_path)
{
    if (size_error)
    {
        std::cerr << std::format("Cannot read size of {}\n", shared_memory_path.string());
        return false;
    }
    return true;
}

bool check_file_opened(llvm::Expected<llvm::sys::fs::file_t>& file)
{
    if (! file)
    {
        std::cerr << llvm::toString(file.takeError()) + "\n";
        return false;
    }
    return true;
}

bool check_file_mapped(std::error_code map_error, const std::filesystem::path& shared_memory_path)
{
    if (map_error)
    {
        std::cerr << std::format("Cannot map {}\n", shared_memory_path.string());
        return false;
    }
    return true;
}

struct Heartbeat
{
    std::atomic_ref<std::uint32_t> value;
    std::uint32_t last;
    std::chrono::steady_clock::time_point changed;
};

void exit_if_backend_gone(Heartbeat& heartbeat)
{
    auto now = std::chrono::steady_clock::now();
    std::uint32_t value = heartbeat.value.load(std::memory_order_relaxed);
    if (value != heartbeat.last)
    {
        heartbeat.last = value;
        heartbeat.changed = now;
    }
    else if (now - heartbeat.changed > std::chrono::seconds(2))
    {
        std::cerr << "shm stop: backend heartbeat lost\n";
        std::exit(EXIT_OK);
    }
}

void send_output(shm::SharedMemoryHeader& header, char* output_area, const std::string& output, std::uint32_t output_result)
{
    std::memcpy(output_area, output.data(), output.size());
    header.output_size = static_cast<std::uint32_t>(output.size());
    header.output_result = output_result;
    std::atomic_ref<std::uint32_t>(header.state).store(static_cast<std::uint32_t>(shm::State::Response), std::memory_order_release);
}

void clear_classes(astfri::TranslationUnit& tu)
{
    for (astfri::ClassDefStmt* def : tu.classes)
    {
        def->vars.clear();
        def->constructors.clear();
        def->destructors.clear();
        def->methods.clear();
        def->tparams.clear();
        def->interfaces.clear();
        def->bases.clear();
        def->baseTypes.clear();
        def->interfaceTypes.clear();
        def->incompleteBases.clear();
    }
    for (astfri::InterfaceDefStmt* def : tu.interfaces)
    {
        def->methods.clear();
        def->tparams.clear();
        def->bases.clear();
        def->baseTypes.clear();
    }
}

void handle_request(shm::SharedMemoryHeader& header, char* data, std::size_t data_size)
{
    std::cerr << std::format("shm request: input_type={} output_type={} input_size={} config_size={}\n",
                             header.input_type, header.output_type, header.input_size, header.config_size);

    std::string output;
    std::uint32_t output_result = EXIT_OK;
    astfri::TranslationUnit tu;
    std::istringstream input(std::string(data, header.input_size));
    std::string_view config(data + header.input_size, header.config_size);

    try
    {
        tu = load_input(static_cast<InputType>(header.input_type), input);
    }
    catch (const std::exception& error)
    {
        output = error.what();
        output_result = EXIT_INPUT_LIB_ERROR;
    }

    if (output_result == EXIT_OK)
    {
        try
        {
            std::ostringstream out;
            write_output(static_cast<OutputType>(header.output_type), tu, config, out);
            output = std::move(out).str();
        }
        catch (const std::exception& error)
        {
            output = error.what();
            output_result = EXIT_OUTPUT_LIB_ERROR;
        }
    }
    clear_classes(tu);

    char* output_area = data + header.input_size + header.config_size;
    std::size_t capacity = data_size - header.input_size - header.config_size;
    if (output.size() > capacity)
    {
        output = std::string("Output does not fit into shared memory").substr(0, capacity);
        output_result = EXIT_OUTPUT_LIB_ERROR;
    }
    send_output(header, output_area, output, output_result);

    std::cerr << std::format("shm response: output_result={} output_size={}\n", output_result, output.size());
}

} // namespace

bool run_shm_server(const std::filesystem::path& shared_memory_path)
{
    namespace fs = llvm::sys::fs;

    std::uint64_t shared_memory_size = 0;
    std::error_code size_error = fs::file_size(shared_memory_path.string(), shared_memory_size);
    if (!check_size_read(size_error, shared_memory_path))
    {
        return false;
    }

    auto file = fs::openNativeFileForReadWrite(shared_memory_path.string(), fs::CD_OpenExisting, fs::OF_None);
    if (!check_file_opened(file))
    {
        return false;
    }

    std::error_code map_error;
    fs::mapped_file_region shared_memory(*file, fs::mapped_file_region::readwrite, shared_memory_size, 0, map_error);
    fs::closeFile(*file);
    if (!check_file_mapped(map_error, shared_memory_path))
    {
        return false;
    }

    shm::SharedMemoryHeader* header = reinterpret_cast<shm::SharedMemoryHeader*>(shared_memory.data());
    char* data = shared_memory.data() + sizeof(shm::SharedMemoryHeader);
    const std::size_t data_size = shared_memory_size - sizeof(shm::SharedMemoryHeader);

    std::cerr << std::format("shm ready: {}, {} B\n", shared_memory_path.string(), shared_memory_size);

    Heartbeat heartbeat{std::atomic_ref<std::uint32_t>(header->heartbeat), 0, std::chrono::steady_clock::now()};
    std::atomic_ref<std::uint32_t> state(header->state);

    while (true)
    {
        if (state.load(std::memory_order_acquire) == static_cast<std::uint32_t>(shm::State::Request))
        {
            handle_request(*header, data, data_size);
        }

        exit_if_backend_gone(heartbeat);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

} // namespace astfri::service
