#pragma once

#include "student_accounts/logging.hpp"

#include <filesystem>
#include <cstddef>
#include <string>
#include <vector>

namespace student_accounts {

/**
 * @brief Configuration for propagating account files to compute nodes.
 */
struct SynchronizationConfig {
    /**
     * @brief Compute nodes that must all receive the account files.
     */
    std::vector<std::string> compute_nodes = {
        "cpu01", "cpu02", "cpu03", "cpu04", "cpu05", "gpu01", "gpu02"
    };

    /**
     * @brief Local account files to stage and promote on each compute node.
     */
    std::vector<std::filesystem::path> files = {
        "/etc/passwd", "/etc/shadow", "/etc/group", "/etc/gshadow", "/etc/subuid", "/etc/subgid"
    };

    /**
     * @brief Extra SSH options used by ssh and rsync.
     */
    std::vector<std::string> ssh_options = {"-o", "StrictHostKeyChecking=yes"};

    /**
     * @brief Persistent staging directory on each compute node.
     */
    std::filesystem::path remote_stage_dir = "/root/.student_accounts_stage";

    /**
     * @brief Maximum number of compute nodes synchronized at the same time.
     */
    std::size_t max_parallel_nodes = 8;
};

/**
 * @brief Synchronize account files to all compute nodes concurrently.
 *
 * Node work is bounded by max_parallel_nodes. File synchronization within a
 * node remains sequential to keep logs readable and remote load modest.
 */
void synchronize_account_files(const SynchronizationConfig& config, Logger& logger);

} // namespace student_accounts
