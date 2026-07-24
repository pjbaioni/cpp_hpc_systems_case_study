#include "student_accounts/appendable_storage.hpp"
#include "student_accounts/csv.hpp"
#include "student_accounts/provision.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

namespace {

std::string env_or(const char* name, const std::string& fallback)
{
    const char* value = std::getenv(name);
    return value == nullptr || std::string(value).empty() ? fallback : value;
}

bool env_bool_or(const char* name, bool fallback)
{
    const char* value = std::getenv(name);
    if (value == nullptr) {
        return fallback;
    }

    const std::string text(value);
    return text == "1" || text == "true" || text == "TRUE" || text == "yes" || text == "YES";
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::cerr << "Error: CSV file path is required\n";
        std::cerr << "Usage: " << argv[0] << " /path/to/data.csv\n";
        return 1;
    }

    try {
        student_accounts::OStreamLog stderr_sink(std::cerr);
        student_accounts::Logger logger(stderr_sink);

        student_accounts::ProvisionConfig config;
        config.nfs_home = env_or("NFS_HOME", "/home");
        config.nfs_work = env_or("NFS_WORK", "/work");
        config.known_hosts_source = env_or("KNOWN_HOSTS_SOURCE", "/root/initial_known_hosts");
        config.validate_ssh = env_bool_or("VALIDATE_SSH", true);

        const auto records = student_accounts::read_student_csv(argv[1]);
        student_accounts::provision_users(records, config, logger);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
