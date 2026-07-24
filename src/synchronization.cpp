#include "student_accounts/synchronization.hpp"

#include "student_accounts/process.hpp"
#include "student_accounts/thread_pool.hpp"

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <unistd.h>

namespace student_accounts {
namespace {

void require_root()
{
    if (geteuid() != 0) {
        throw std::runtime_error("This command must be run as root");
    }
}

std::string shell_quote(const std::string& value)
{
    std::string quoted = "'";
    for (const char c : value) {
        if (c == '\'') {
            quoted += "'\\''";
        } else {
            quoted.push_back(c);
        }
    }
    quoted += "'";
    return quoted;
}

std::vector<std::string> ssh_command_for(const std::string& node,
                                         const SynchronizationConfig& config,
                                         const std::string& remote_command)
{
    std::vector<std::string> command = {"ssh"};
    command.insert(command.end(), config.ssh_options.begin(), config.ssh_options.end());
    command.push_back(node);
    command.push_back(remote_command);
    return command;
}

std::string rsync_remote_shell(const SynchronizationConfig& config)
{
    std::string ssh_command = "ssh";
    for (const auto& option : config.ssh_options) {
        ssh_command += " " + option;
    }
    return ssh_command;
}

struct InstallSpec {
    std::filesystem::path source;
    std::string owner;
    std::string group;
    std::string mode;
};

std::optional<InstallSpec> install_spec_for(const std::filesystem::path& source)
{
    const auto filename = source.filename().string();
    if (filename == "passwd") {
        return InstallSpec{source, "root", "root", "0644"};
    }
    if (filename == "shadow") {
        return InstallSpec{source, "root", "shadow", "0640"};
    }
    if (filename == "group") {
        return InstallSpec{source, "root", "root", "0644"};
    }
    if (filename == "gshadow") {
        return InstallSpec{source, "root", "shadow", "0640"};
    }
    if (filename == "subuid") {
        return InstallSpec{source, "root", "root", "0644"};
    }
    if (filename == "subgid") {
        return InstallSpec{source, "root", "root", "0644"};
    }
    return std::nullopt;
}

std::string promotion_command(const SynchronizationConfig& config)
{
    std::string command;
    for (const auto& file : config.files) {
        const auto spec = install_spec_for(file);
        if (!spec.has_value()) {
            throw std::runtime_error("missing install metadata for " + file.string());
        }

        const auto staged = config.remote_stage_dir / file.filename();
        if (!command.empty()) {
            command += " && ";
        }
        command += "install -o " + shell_quote(spec->owner)
            + " -g " + shell_quote(spec->group)
            + " -m " + shell_quote(spec->mode)
            + " " + shell_quote(staged.string())
            + " " + shell_quote(file.string());
    }
    return command;
}

bool synchronize_node(const std::string& node, const SynchronizationConfig& config, Logger& logger)
{
    logger.info("Starting synchronization to " + node + "...");

    if (!command_succeeded(ssh_command_for(
            node, config, "mkdir -p " + shell_quote(config.remote_stage_dir.string())))) {
        logger.error("Failed to prepare staging directory on " + node);
        return false;
    }

    bool all_transfers_succeeded = true;
    const auto remote_shell = rsync_remote_shell(config);

    for (const auto& file : config.files) {
        if (!std::filesystem::is_regular_file(file)) {
            logger.warning(file.string() + " does not exist, skipping");
            all_transfers_succeeded = false;
            continue;
        }

        const auto staged = config.remote_stage_dir / file.filename();

        // Previous shell behavior: rsync -avopt -e "ssh ..." file node:file
        std::vector<std::string> command = {
            "rsync", "-av", "--numeric-ids", "-e", remote_shell, file.string(), node + ":" + staged.string()
        };

        if (command_succeeded(command)) {
            logger.success("Successfully staged " + file.string() + " on " + node);
        } else {
            logger.error("Failed to stage " + file.string() + " on " + node);
            all_transfers_succeeded = false;
        }
    }

    if (!all_transfers_succeeded) {
        logger.error("Skipping account file promotion on " + node + " because staging failed");
        return false;
    }

    if (command_succeeded(ssh_command_for(node, config, promotion_command(config)))) {
        logger.success("Successfully promoted staged account files on " + node);
        return true;
    } else {
        logger.error("Failed to promote staged account files on " + node);
        return false;
    }
}

} // namespace

void synchronize_account_files(const SynchronizationConfig& config, Logger& logger)
{
    require_root();
    logger.info("Starting file synchronization across compute nodes");

    const auto worker_count = std::max<std::size_t>(
        1, std::min(config.max_parallel_nodes, config.compute_nodes.size()));
    ThreadPool pool(worker_count);
    std::atomic_bool all_nodes_succeeded = true;

    for (const auto& node : config.compute_nodes) {
        pool.enqueue([&config, &logger, &all_nodes_succeeded, node] {
            if (!synchronize_node(node, config, logger)) {
                all_nodes_succeeded.store(false, std::memory_order_relaxed);
            }
        });
    }
    pool.wait();

    if (!all_nodes_succeeded.load(std::memory_order_relaxed)) {
        logger.error("File synchronization failed for at least one compute node");
        throw std::runtime_error("account file synchronization failed");
    }

    logger.info("File synchronization completed");
}

} // namespace student_accounts
