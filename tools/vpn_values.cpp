#include "student_accounts/csv.hpp"
#include "student_accounts/vpn.hpp"

#include <exception>
#include <iostream>

int main(int argc, char** argv)
{
    if (argc < 2) {
        std::cerr << "Error: CSV file path is required\n";
        std::cerr << "Usage: " << argv[0] << " /path/to/data.csv\n";
        return 1;
    }

    try {
        const auto records = student_accounts::read_student_csv(argv[1]);
        const auto codes = student_accounts::extract_vpn_codes(records);

        std::cout << "Student codes: " << student_accounts::join_codes(codes.student_codes) << '\n';
        std::cout << "Other codes: " << student_accounts::join_codes(codes.other_codes) << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
