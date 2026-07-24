#include "student_accounts/csv.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace student_accounts {
namespace {

std::string trim(std::string value)
{
    auto not_space = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
    return value;
}

std::vector<std::string> split_semicolon_csv_line(const std::string& line)
{
    std::vector<std::string> fields;
    std::string field;
    bool in_quotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '"') {
            if (in_quotes && i + 1 < line.size() && line[i + 1] == '"') {
                field.push_back('"');
                ++i;
            } else {
                in_quotes = !in_quotes;
            }
        } else if (c == ';' && !in_quotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field.push_back(c);
        }
    }

    fields.push_back(trim(field));
    return fields;
}

std::string normalize_expiry_date(const std::string& input)
{
    static const std::regex date_re(R"(^\s*(\d{1,2})/(\d{1,2})/(\d{4})\s*$)");
    std::smatch match;
    if (!std::regex_match(input, match, date_re)) {
        return trim(input);
    }

    std::ostringstream out;
    out << match[3].str() << '-';
    if (match[2].str().size() == 1) {
        out << '0';
    }
    out << match[2].str() << '-';
    if (match[1].str().size() == 1) {
        out << '0';
    }
    out << match[1].str();
    return out.str();
}

} // namespace

std::vector<StudentRecord> read_student_csv(const std::filesystem::path& csv_file)
{
    std::ifstream input(csv_file);
    if (!input) {
        throw std::runtime_error("CSV file does not exist or cannot be opened: " + csv_file.string());
    }

    std::vector<StudentRecord> records;
    std::string line;
    bool first_line = true;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }

        auto fields = split_semicolon_csv_line(line);
        if (first_line) {
            first_line = false;
            if (!fields.empty() && fields.front() == "Id") {
                continue;
            }
        }

        if (fields.size() < 8) {
            continue;
        }

        records.push_back(StudentRecord{
            .id = fields[0],
            .email = fields[3],
            .name = fields[4],
            .role = fields[5],
            .expiry_date = normalize_expiry_date(fields[6]),
            .ssh_key = fields[7],
        });
    }

    return records;
}

std::vector<StudentRecord> last_record_per_email(const std::vector<StudentRecord>& records)
{
    std::map<std::string, StudentRecord> by_email;
    for (const auto& record : records) {
        if (!record.email.empty()) {
            by_email[record.email] = record;
        }
    }

    std::vector<StudentRecord> result;
    result.reserve(by_email.size());
    for (const auto& [_, record] : by_email) {
        result.push_back(record);
    }
    return result;
}

std::string username_from_email(std::string_view email)
{
    const auto at = email.find('@');
    const auto local_part = at == std::string_view::npos ? email : email.substr(0, at);
    std::string username = "u";
    username += local_part;
    return username;
}

bool is_valid_ed25519_key(std::string_view ssh_key)
{
    return ssh_key.rfind("ssh-ed25519", 0) == 0;
}

bool is_student_role(std::string_view role)
{
    return role.find("MSc student") != std::string_view::npos
        || role.find("BSc student") != std::string_view::npos;
}

} // namespace student_accounts
