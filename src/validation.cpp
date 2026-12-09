#include "validation.h"

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>

std::string trim_string(const std::string& input) {
    std::size_t start = 0;
    while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start]))) {
        ++start;
    }

    std::size_t end = input.size();
    while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1]))) {
        --end;
    }

    return input.substr(start, end - start);
}

bool is_blank_string(const std::string& input) {
    return trim_string(input).empty();
}

bool parse_positive_amount(const std::string& raw_amount, double* out_amount) {
    std::string trimmed = trim_string(raw_amount);
    if (trimmed.empty()) {
        return false;
    }

    int dot_count = 0;
    int digit_count = 0;

    for (std::size_t i = 0; i < trimmed.size(); ++i) {
        unsigned char ch = static_cast<unsigned char>(trimmed[i]);
        if (std::isdigit(ch)) {
            ++digit_count;
        } else if (ch == '.') {
            ++dot_count;
            if (dot_count > 1) {
                return false;
            }
        } else {
            // Chan dau am, chu cai va ky tu la
            return false;
        }
    }

    if (digit_count == 0) {
        return false;
    }

    char* end_ptr = nullptr;
    double parsed = std::strtod(trimmed.c_str(), &end_ptr);
    if (end_ptr == nullptr || *end_ptr != '\0') {
        return false;
    }
    if (!std::isfinite(parsed) || parsed <= 0.0) {
        return false;
    }

    if (out_amount != nullptr) {
        *out_amount = parsed;
    }
    return true;
}

bool validate_basic_transaction_input(
    const std::string& raw_date,
    const std::string& raw_amount,
    double* out_amount,
    std::string* out_error
) {
    if (is_blank_string(raw_date)) {
        if (out_error != nullptr) {
            *out_error = "Vui lòng nhập ngày giao dịch (DD/MM/YYYY).";
        }
        return false;
    }

    if (is_blank_string(raw_amount)) {
        if (out_error != nullptr) {
            *out_error = "Vui lòng nhập số tiền giao dịch.";
        }
        return false;
    }

    double parsed_amount = 0.0;
    if (!parse_positive_amount(raw_amount, &parsed_amount)) {
        if (out_error != nullptr) {
            *out_error = "Số tiền không hợp lệ. Chỉ nhập số dương lớn hơn 0.";
        }
        return false;
    }

    if (out_amount != nullptr) {
        *out_amount = parsed_amount;
    }
    if (out_error != nullptr) {
        out_error->clear();
    }
    return true;
}
