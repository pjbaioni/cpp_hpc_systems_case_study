#pragma once

#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <string_view>

namespace student_accounts {

/**
 * @brief Minimal append-only sink abstraction.
 *
 * The rest of the library only needs "append one record"; concrete sinks can
 * write to stderr, stdout, files, tests, or any future audit backend.
 */
class AppendableStorage {
public:
    virtual ~AppendableStorage() = default;
    virtual void append(std::string_view record) = 0;
};

/**
 * @brief Append records to a permanent file using RAII-managed file handles.
 */
class PermanentLog final : public AppendableStorage {
public:
    explicit PermanentLog(std::string_view filename);
    void append(std::string_view record) override;

private:
    std::ofstream file_;
};

/**
 * @brief Append records to an existing output stream.
 */
class OStreamLog final : public AppendableStorage {
public:
    explicit OStreamLog(std::ostream& output);
    void append(std::string_view record) override;

private:
    std::ostream& output_;
};

/**
 * @brief Serialize append calls to an underlying sink.
 */
class SynchronizedAppendable final : public AppendableStorage {
public:
    explicit SynchronizedAppendable(AppendableStorage& inner);
    void append(std::string_view record) override;

private:
    AppendableStorage& inner_;
    std::mutex mutex_;
};

} // namespace student_accounts
