#pragma once

#include "student_accounts/csv.hpp"
#include "student_accounts/logging.hpp"

#include <filesystem>

namespace student_accounts {

/**
 * @brief Paths and policy knobs for local account provisioning.
 */
struct ProvisionConfig {
    std::filesystem::path nfs_home = "/home";
    std::filesystem::path nfs_work = "/work";
    std::filesystem::path known_hosts_source = "/root/initial_known_hosts";
    bool validate_ssh = true;
};

/**
 * @brief Create or update local Linux users from the CSV records.
 *
 * This performs privileged account, ownership, permission, and quota changes.
 */
void provision_users(const std::vector<StudentRecord>& records,
                     const ProvisionConfig& config,
                     Logger& logger);

} // namespace student_accounts
