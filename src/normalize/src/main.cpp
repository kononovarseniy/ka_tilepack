#include <cstdlib>
#include <filesystem>
#include <iostream>

#include <boost/program_options.hpp>

#include <fmt/format.h>

#include "normalize.hpp"

int main(const int argc, char * const argv[])
{
    using namespace ka;

    const auto args = [&]
    {
        namespace po = boost::program_options;

        po::options_description desc("Available parameters");
        desc.add_options()("help,h", "Show this help message and exit");
        desc.add_options()("input,i", po::value<std::filesystem::path>()->required(), "Input sqlite database");
        desc.add_options()("output,o", po::value<std::filesystem::path>()->required(), "Output sqlite database");
        desc.add_options()("batch,b", po::value<size_t>()->default_value(10000), "Batch size");

        const auto usage = [&]
        {
            const auto program_name = std::filesystem::path(argv[0]).filename();
            std::cout << fmt::format("Usage: {} -i input.db -o output.db\n", program_name.c_str()) << desc;
        };
        po::variables_map vm;
        try
        {
            po::store(po::parse_command_line(argc, argv, desc), vm);
            if (vm.count("help"))
            {
                usage();
                std::exit(EXIT_SUCCESS);
            }
            po::notify(vm);
        }
        catch (const po::error & error)
        {
            std::cerr << fmt::format("Failed to parse arguments: {}\n", error.what()) << std::endl;
            usage();
            std::exit(EXIT_FAILURE);
        }
        return NormalizeArguments {
            .input = vm["input"].as<std::filesystem::path>(),
            .output = vm["output"].as<std::filesystem::path>(),
            .batch_size = vm["batch"].as<size_t>(),
        };
    }();

    normalize(args);

    return EXIT_SUCCESS;
}
