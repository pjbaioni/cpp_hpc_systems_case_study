#pragma once

#include "student_accounts/appendable_storage.hpp"

#include <string>
#include <string_view>

namespace student_accounts {

enum class LogLevel {
    info,
    warning,
    error,
    success
};

/**
 * @brief Timestamped logger compatible with the old shell script format.
 */
class Logger {
public:
    explicit Logger(AppendableStorage& sink);

    void log(LogLevel level, std::string_view message);
    void info(std::string_view message);
    void warning(std::string_view message);
    void error(std::string_view message);
    void success(std::string_view message);

private:
    AppendableStorage& sink_;
};

} // namespace student_accounts
