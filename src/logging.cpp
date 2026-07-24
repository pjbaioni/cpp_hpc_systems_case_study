#include "student_accounts/logging.hpp"

#include <chrono>
#include <iomanip>
#include <sstream>

namespace student_accounts {
namespace {

std::string level_name(LogLevel level)
{
    switch (level) {
    case LogLevel::info:
        return "INFO";
    case LogLevel::warning:
        return "WARNING";
    case LogLevel::error:
        return "ERROR";
    case LogLevel::success:
        return "SUCCESS";
    }
    return "INFO";
}

std::string timestamp()
{
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);

    std::tm local_time{};
    localtime_r(&time, &local_time);

    std::ostringstream out;
    out << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

} // namespace

PermanentLog::PermanentLog(std::string_view filename)
    : file_(std::string(filename), std::ios::app)
{
}

void PermanentLog::append(std::string_view record)
{
    if (file_.is_open()) {
        file_ << record << '\n';
    }
}

OStreamLog::OStreamLog(std::ostream& output)
    : output_(output)
{
}

void OStreamLog::append(std::string_view record)
{
    output_ << record << '\n';
}

SynchronizedAppendable::SynchronizedAppendable(AppendableStorage& inner)
    : inner_(inner)
{
}

void SynchronizedAppendable::append(std::string_view record)
{
    const std::scoped_lock lock(mutex_);
    inner_.append(record);
}

Logger::Logger(AppendableStorage& sink)
    : sink_(sink)
{
}

void Logger::log(LogLevel level, std::string_view message)
{
    std::string record = "[" + timestamp() + "] [" + level_name(level) + "] ";
    record += message;
    sink_.append(record);
}

void Logger::info(std::string_view message)
{
    log(LogLevel::info, message);
}

void Logger::warning(std::string_view message)
{
    log(LogLevel::warning, message);
}

void Logger::error(std::string_view message)
{
    log(LogLevel::error, message);
}

void Logger::success(std::string_view message)
{
    log(LogLevel::success, message);
}

} // namespace student_accounts
