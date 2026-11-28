#ifndef ASTFRI_SERVICE_SHM_HEADER_HPP
#define ASTFRI_SERVICE_SHM_HEADER_HPP

#include <cstdint>

namespace astfri::service::shm {

enum class State : std::uint32_t
{
    Free     = 0,
    Request  = 1,
    Response = 2
};

enum class OutputResult : std::uint32_t
{
    Done = 0,
    More = 2
};

struct SharedMemoryHeader
{
    std::uint32_t block_count;
    std::uint32_t block_size;
    std::uint32_t heartbeat;
};

struct BlockHeader
{
    std::uint32_t state;
    std::uint32_t input_type;
    std::uint32_t output_type;
    std::uint32_t input_size;
    std::uint32_t config_size;
    std::uint32_t output_result;
    std::uint32_t output_size;
};

static_assert(sizeof(SharedMemoryHeader) == 12);
static_assert(sizeof(BlockHeader) == 28);

} // namespace astfri::service::shm

#endif
