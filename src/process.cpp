#include "student_accounts/process.hpp"

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>

namespace student_accounts {

CommandResult run_command(std::span<const std::string> args)
{
    if (args.empty()) {
        throw std::invalid_argument("run_command requires at least one argument");
    }

    std::vector<char*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& arg : args) {
        argv.push_back(const_cast<char*>(arg.c_str()));
    }
    argv.push_back(nullptr);

    const pid_t pid = fork();
    if (pid < 0) {
        throw std::runtime_error(std::string("fork failed: ") + std::strerror(errno));
    }

    if (pid == 0) {
        execvp(argv[0], argv.data());
        _exit(127);
    }

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        throw std::runtime_error(std::string("waitpid failed: ") + std::strerror(errno));
    }

    if (WIFEXITED(status)) {
        return CommandResult{.exit_code = WEXITSTATUS(status)};
    }

    if (WIFSIGNALED(status)) {
        return CommandResult{.exit_code = 128 + WTERMSIG(status)};
    }

    return CommandResult{.exit_code = -1};
}

bool command_succeeded(std::span<const std::string> args)
{
    return run_command(args).exit_code == 0;
}

} // namespace student_accounts
