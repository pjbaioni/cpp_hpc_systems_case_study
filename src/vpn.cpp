#include "student_accounts/vpn.hpp"

#include <regex>
#include <set>
#include <sstream>

namespace student_accounts {

VpnCodes extract_vpn_codes(const std::vector<StudentRecord>& records)
{
    static const std::regex code_re(R"((\d{8})@polimi\.it)");
    std::set<std::string> students;
    std::set<std::string> others;

    for (const auto& record : records) {
        std::smatch match;
        if (!std::regex_search(record.email, match, code_re)) {
            continue;
        }

        if (is_student_role(record.role)) {
            students.insert(match[1].str());
        } else {
            others.insert(match[1].str());
        }
    }

    return VpnCodes{
        .student_codes = {students.begin(), students.end()},
        .other_codes = {others.begin(), others.end()},
    };
}

std::string join_codes(const std::vector<std::string>& codes)
{
    std::ostringstream out;
    for (std::size_t i = 0; i < codes.size(); ++i) {
        if (i != 0) {
            out << ',';
        }
        out << codes[i];
    }
    return out.str();
}

} // namespace student_accounts
