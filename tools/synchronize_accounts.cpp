#include "student_accounts/appendable_storage.hpp"
#include "student_accounts/synchronization.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::vector<std::string> split_csv_env(const char* name, std::vector<std::string> fallback)
{
    const char* value = std::getenv(name);
    if (value == nullptr || std::string(value).empty()) {
        return fallback;
    }

    std::vector<std::string> result;
    std::stringstream stream(value);
    std::string item;
    while (std::getline(stream, item, ',')) {
        if (!item.empty()) {
            result.push_back(item);
        }
    }
    return result.empty() ? fallback : result;
}

std::size_t env_size_or(const char* name, std::size_t fallback)
{
    const char* value = std::getenv(name);
    if (value == nullptr || std::string(value).empty()) {
        return fallback;
    }

    std::size_t parsed_chars = 0;
    const auto parsed = std::stoul(value, &parsed_chars);
    if (parsed_chars != std::string(value).size() || parsed == 0) {
        throw std::runtime_error(std::string("invalid positive integer in ") + name);
    }
    return parsed;
}

} // namespace

int main()
{
    try {
        student_accounts::OStreamLog stderr_sink(std::cerr);
        student_accounts::SynchronizedAppendable synchronized(stderr_sink);
        student_accounts::Logger logger(synchronized);

        student_accounts::SynchronizationConfig config;
        config.compute_nodes = split_csv_env("COMPUTE_NODES", config.compute_nodes);
        config.max_parallel_nodes = env_size_or("MAX_PARALLEL_NODES", config.max_parallel_nodes);

        student_accounts::synchronize_account_files(config, logger);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
