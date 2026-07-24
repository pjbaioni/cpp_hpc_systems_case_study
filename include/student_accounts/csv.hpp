#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace student_accounts {

/**
 * @brief One relevant row from the user CSV input.
 */
struct StudentRecord {
    std::string id;
    std::string email;
    std::string name;
    std::string role;
    std::string expiry_date;
    std::string ssh_key;
};

/**
 * @brief Parse the semicolon-separated Microsoft Forms export.
 *
 * Rows are returned in file order. Date values are normalized from dd/mm/yyyy
 * to yyyy-mm-dd to match chage and useradd expectations.
 */
std::vector<StudentRecord> read_student_csv(const std::filesystem::path& csv_file);

/**
 * @brief Deduplicate records by email, preserving the shell script behavior.
 *
 * If the same email appears more than once, the last occurrence wins.
 */
std::vector<StudentRecord> last_record_per_email(const std::vector<StudentRecord>& records);

/**
 * @brief Convert a Polimi email address into the local account name.
 */
std::string username_from_email(std::string_view email);

/**
 * @brief Check whether an SSH public key uses the accepted ed25519 prefix.
 */
bool is_valid_ed25519_key(std::string_view ssh_key);

/**
 * @brief Check whether a role string should be classified as student.
 */
bool is_student_role(std::string_view role);

} // namespace student_accounts
