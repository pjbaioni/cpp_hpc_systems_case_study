#pragma once

#include <span>
#include <string>
#include <vector>

namespace student_accounts {

/**
 * @brief Exit status returned by a spawned process.
 */
struct CommandResult {
    int exit_code = -1;
};

/**
 * @brief Execute a command without invoking a shell.
 */
CommandResult run_command(std::span<const std::string> args);

/**
 * @brief Execute a command and return true only for exit code 0.
 */
bool command_succeeded(std::span<const std::string> args);

} // namespace student_accounts
