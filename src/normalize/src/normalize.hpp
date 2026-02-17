#pragma once
#include <filesystem>

namespace ka
{

struct NormalizeArguments final
{
    std::filesystem::path input;
    std::filesystem::path output;
    size_t batch_size;
};

void normalize(const NormalizeArguments & args);

} // namespace ka
