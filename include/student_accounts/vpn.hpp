#pragma once

#include "student_accounts/csv.hpp"

#include <string>
#include <vector>

namespace student_accounts {

/**
 * @brief Numeric Polimi codes grouped by VPN/person category.
 */
struct VpnCodes {
    std::vector<std::string> student_codes;
    std::vector<std::string> other_codes;
};

/**
 * @brief Extract sorted unique Polimi numeric codes split by student role.
 */
VpnCodes extract_vpn_codes(const std::vector<StudentRecord>& records);

/**
 * @brief Join numeric codes with commas for terminal output.
 */
std::string join_codes(const std::vector<std::string>& codes);

} // namespace student_accounts
