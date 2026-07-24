#include "student_accounts/provision.hpp"

#include "student_accounts/process.hpp"

#include <filesystem>
#include <fstream>
#include <grp.h>
#include <pwd.h>
#include <stdexcept>
#include <string>
#include <sys/mount.h>
#include <sys/stat.h>
#include <unistd.h>

namespace student_accounts {
namespace {

bool group_exists(const std::string& group)
{
    return getgrnam(group.c_str()) != nullptr;
}

bool user_exists(const std::string& username)
{
    return getpwnam(username.c_str()) != nullptr;
}

void require_root()
{
    if (geteuid() != 0) {
        throw std::runtime_error("This command must be run as root");
    }
}

void chmod_path(const std::filesystem::path& path, mode_t mode)
{
    if (chmod(path.c_str(), mode) != 0) {
        throw std::runtime_error("chmod failed for " + path.string());
    }
}

void chown_recursive(const std::filesystem::path& path, uid_t uid, gid_t gid)
{
    if (!std::filesystem::exists(path)) {
        return;
    }

    if (chown(path.c_str(), uid, gid) != 0) {
        throw std::runtime_error("chown failed for " + path.string());
    }

    if (!std::filesystem::is_directory(path)) {
        return;
    }

    for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
        if (chown(entry.path().c_str(), uid, gid) != 0) {
            throw std::runtime_error("chown failed for " + entry.path().string());
        }
    }
}

void write_file(const std::filesystem::path& path, const std::string& value)
{
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("cannot write " + path.string());
    }
    output << value << '\n';
}

void append_line_if_missing(const std::filesystem::path& path, const std::string& value)
{
    {
        std::ifstream input(path);
        std::string line;
        while (std::getline(input, line)) {
            if (line == value) {
                return;
            }
        }
    }

    std::ofstream output(path, std::ios::app);
    if (!output) {
        throw std::runtime_error("cannot append " + path.string());
    }
    output << value << '\n';
}

uid_t uid_for(const std::string& username)
{
    const passwd* entry = getpwnam(username.c_str());
    if (entry == nullptr) {
        throw std::runtime_error("cannot resolve user " + username);
    }
    return entry->pw_uid;
}

gid_t gid_for_group(const std::string& group_name)
{
    const group* entry = getgrnam(group_name.c_str());
    if (entry == nullptr) {
        throw std::runtime_error("cannot resolve group " + group_name);
    }
    return entry->gr_gid;
}

gid_t primary_gid_for(const std::string& username)
{
    const passwd* entry = getpwnam(username.c_str());
    if (entry == nullptr) {
        throw std::runtime_error("cannot resolve user " + username);
    }
    return entry->pw_gid;
}

bool mount_options_contain(const std::filesystem::path& mount_point,
                           const std::vector<std::string>& needles)
{
    std::ifstream mounts("/proc/mounts");
    std::string device;
    std::string path;
    std::string type;
    std::string options;

    while (mounts >> device >> path >> type >> options) {
        if (path != mount_point.string()) {
            continue;
        }
        for (const auto& needle : needles) {
            if (options.find(needle) != std::string::npos) {
                return true;
            }
        }
        return false;
    }

    return false;
}

} // namespace

void provision_users(const std::vector<StudentRecord>& records,
                     const ProvisionConfig& config,
                     Logger& logger)
{
    require_root();

    if (!group_exists("students")) {
        if (!command_succeeded(std::vector<std::string>{"groupadd", "students"})) {
            throw std::runtime_error("failed to create students group");
        }
        logger.info("Created 'students' group");
    }

    logger.info("Started processing users from CSV");
    for (const auto& record : last_record_per_email(records)) {
        const auto username = username_from_email(record.email);
        const auto home = config.nfs_home / username;
        const auto ssh_dir = home / ".ssh";
        const auto authorized_keys = ssh_dir / "authorized_keys";
        const auto work = config.nfs_work / username;

        if (user_exists(username)) {
            command_succeeded(std::vector<std::string>{"chage", "-E", record.expiry_date, username});
            logger.info("Updated expiry date for existing user " + username);

            if (config.validate_ssh) {
                if (is_valid_ed25519_key(record.ssh_key)) {
                    append_line_if_missing(authorized_keys, record.ssh_key);
                    logger.info("Ensured SSH key for existing user " + username);
                } else {
                    logger.warning("Invalid SSH key for existing user " + username);
                }
            }
            continue;
        }

        if (config.validate_ssh && !is_valid_ed25519_key(record.ssh_key)) {
            logger.warning("Skipping user creation for " + username + " due to invalid SSH key");
            continue;
        }

        if (!command_succeeded(std::vector<std::string>{
                "useradd", "-m", "-d", home.string(), "-s", "/bin/bash",
                "-G", "students", "-c", record.expiry_date, username})) {
            throw std::runtime_error("failed to create user " + username);
        }
        logger.info("Created user " + username + " with home directory " + home.string());

        command_succeeded(std::vector<std::string>{"chage", "-E", record.expiry_date, username});
        logger.info("Set account expiry for " + username + " to " + record.expiry_date);

        std::filesystem::create_directories(ssh_dir);
        logger.info("Created .ssh directory for " + username);

        if (std::filesystem::is_regular_file(config.known_hosts_source)) {
            std::filesystem::copy_file(config.known_hosts_source, ssh_dir / "known_hosts",
                                       std::filesystem::copy_options::overwrite_existing);
            logger.info("Copied known_hosts for " + username);
        } else {
            logger.warning("Known hosts source file not found at " + config.known_hosts_source.string());
        }

        write_file(authorized_keys, record.ssh_key);
        logger.info("Added provided SSH key to authorized_keys for " + username);

        chmod_path(ssh_dir, 0700);
        chmod_path(authorized_keys, 0600);
        const auto known_hosts = ssh_dir / "known_hosts";
        if (std::filesystem::exists(known_hosts)) {
            chmod_path(known_hosts, 0644);
        }
        logger.info("Set correct permissions for SSH files");

        const auto uid = uid_for(username);
        chmod_path(home, 0700);
        chown_recursive(home, uid, primary_gid_for(username));
        logger.info("Set ownership and permission of home directory to " + username);

        std::filesystem::create_directories(work);
        chown_recursive(work, uid, gid_for_group("students"));
        chmod_path(work, 0750);
        logger.info("Created and set permissions for work directory");

        if (mount_options_contain(config.nfs_home, {"usrquota", "grpquota", "quota"})) {
            if (!command_succeeded(std::vector<std::string>{
                    "setquota", "-u", username, "10G", "13G", "0", "0", config.nfs_home.string()})) {
                logger.warning("Failed to set /home quota for " + username);
            }
            logger.info("Set /home quota for " + username + " (soft 10G, hard 13G)");
        } else {
            logger.warning("/home not mounted with quotas; skipping /home quota for " + username);
        }

        if (mount_options_contain(config.nfs_work, {"usrquota", "grpquota"})) {
            if (!command_succeeded(std::vector<std::string>{
                    "xfs_quota", "-x", "-c", "limit -u bsoft=50g bhard=55g " + username,
                    config.nfs_work.string()})) {
                logger.warning("Failed to set /work quota for " + username);
            }
            logger.info("Set /work quota for " + username + " (soft 50G, hard 55G)");
        } else {
            logger.warning("/work not mounted with XFS quotas; skipping /work quota for " + username);
        }
    }
}

} // namespace student_accounts
