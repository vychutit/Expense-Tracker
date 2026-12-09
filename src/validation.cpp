#include "validation.h"

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

struct Utf8CasePair {
    const char* upper;
    const char* lower;
};

// Bang anh xa chu hoa -> chu thuong tieng Viet (UTF-8)
const Utf8CasePair kVietnameseCaseTable[] = {
    {"À", "à"}, {"Á", "á"}, {"Ả", "ả"}, {"Ã", "ã"}, {"Ạ", "ạ"},
    {"Ă", "ă"}, {"Ằ", "ằ"}, {"Ắ", "ắ"}, {"Ẳ", "ẳ"}, {"Ẵ", "ẵ"}, {"Ặ", "ặ"},
    {"Â", "â"}, {"Ầ", "ầ"}, {"Ấ", "ấ"}, {"Ẩ", "ẩ"}, {"Ẫ", "ẫ"}, {"Ậ", "ậ"},
    {"Đ", "đ"},
    {"È", "è"}, {"É", "é"}, {"Ẻ", "ẻ"}, {"Ẽ", "ẽ"}, {"Ẹ", "ẹ"},
    {"Ê", "ê"}, {"Ề", "ề"}, {"Ế", "ế"}, {"Ể", "ể"}, {"Ễ", "ễ"}, {"Ệ", "ệ"},
    {"Ì", "ì"}, {"Í", "í"}, {"Ỉ", "ỉ"}, {"Ĩ", "ĩ"}, {"Ị", "ị"},
    {"Ò", "ò"}, {"Ó", "ó"}, {"Ỏ", "ỏ"}, {"Õ", "õ"}, {"Ọ", "ọ"},
    {"Ô", "ô"}, {"Ồ", "ồ"}, {"Ố", "ố"}, {"Ổ", "ổ"}, {"Ỗ", "ỗ"}, {"Ộ", "ộ"},
    {"Ơ", "ơ"}, {"Ờ", "ờ"}, {"Ớ", "ớ"}, {"Ở", "ở"}, {"Ỡ", "ỡ"}, {"Ợ", "ợ"},
    {"Ù", "ù"}, {"Ú", "ú"}, {"Ủ", "ủ"}, {"Ũ", "ũ"}, {"Ụ", "ụ"},
    {"Ư", "ư"}, {"Ừ", "ừ"}, {"Ứ", "ứ"}, {"Ử", "ử"}, {"Ữ", "ữ"}, {"Ự", "ự"},
    {"Ỳ", "ỳ"}, {"Ý", "ý"}, {"Ỷ", "ỷ"}, {"Ỹ", "ỹ"}, {"Ỵ", "ỵ"}
};

const std::size_t kVietnameseCaseCount =
    sizeof(kVietnameseCaseTable) / sizeof(kVietnameseCaseTable[0]);

} // namespace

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

std::string utf8_to_lower_vietnamese(const std::string& input) {
    std::string out;
    out.reserve(input.size());

    std::size_t i = 0;
    while (i < input.size()) {
        unsigned char c = static_cast<unsigned char>(input[i]);
        if (c < 0x80) {
            out.push_back(static_cast<char>(std::tolower(c)));
            ++i;
            continue;
        }

        bool matched = false;
        for (std::size_t k = 0; k < kVietnameseCaseCount; ++k) {
            std::size_t ulen = std::strlen(kVietnameseCaseTable[k].upper);
            if (i + ulen <= input.size() &&
                input.compare(i, ulen, kVietnameseCaseTable[k].upper) == 0) {
                out.append(kVietnameseCaseTable[k].lower);
                i += ulen;
                matched = true;
                break;
            }
        }

        if (!matched) {
            out.push_back(input[i]);
            ++i;
        }
    }

    return out;
}

bool is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int days_in_month(int month, int year) {
    switch (month) {
        case 1:
        case 3:
        case 5:
        case 7:
        case 8:
        case 10:
        case 12:
            return 31;
        case 4:
        case 6:
        case 9:
        case 11:
            return 30;
        case 2:
            return is_leap_year(year) ? 29 : 28;
        default:
            return 0;
    }
}

int day_of_week_monday0(int day, int month, int year) {
    // Thuat toan Sakamoto: tra ve 0 = Chu Nhat, 1 = Thu 2, ..., 6 = Thu 7
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = year;
    if (month < 3) {
        y -= 1;
    }
    int sunday0 = (y + y / 4 - y / 100 + y / 400 + t[month - 1] + day) % 7;
    return (sunday0 + 6) % 7; // Chuyen sang 0 = T2, ..., 6 = CN
}

std::string format_date_dmy(int day, int month, int year) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%02d/%02d/%04d", day, month, year);
    return std::string(buffer);
}

bool parse_date_dmy(const std::string& date_str, int* out_day, int* out_month, int* out_year) {
    std::string trimmed = trim_string(date_str);
    if (trimmed.size() != 10) {
        return false;
    }
    if (trimmed[2] != '/' || trimmed[5] != '/') {
        return false;
    }

    const int digit_positions[8] = {0, 1, 3, 4, 6, 7, 8, 9};
    for (int i = 0; i < 8; ++i) {
        unsigned char ch = static_cast<unsigned char>(trimmed[static_cast<std::size_t>(digit_positions[i])]);
        if (!std::isdigit(ch)) {
            return false;
        }
    }

    int day = (trimmed[0] - '0') * 10 + (trimmed[1] - '0');
    int month = (trimmed[3] - '0') * 10 + (trimmed[4] - '0');
    int year = (trimmed[6] - '0') * 1000 +
               (trimmed[7] - '0') * 100 +
               (trimmed[8] - '0') * 10 +
               (trimmed[9] - '0');

    if (year < 1900 || year > 2100) {
        return false;
    }
    if (month < 1 || month > 12) {
        return false;
    }

    int max_day = days_in_month(month, year);
    if (day < 1 || day > max_day) {
        return false;
    }

    if (out_day != nullptr) {
        *out_day = day;
    }
    if (out_month != nullptr) {
        *out_month = month;
    }
    if (out_year != nullptr) {
        *out_year = year;
    }
    return true;
}

bool is_valid_date(const std::string& date_str) {
    return parse_date_dmy(date_str, nullptr, nullptr, nullptr);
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

bool validate_transaction_input(
    const std::string& raw_date,
    const std::string& raw_amount,
    const std::string& category,
    const std::string& raw_note,
    double* out_amount,
    std::string* out_error
) {
    if (is_blank_string(raw_date)) {
        if (out_error != nullptr) {
            *out_error = "Vui lòng nhập ngày giao dịch (định dạng DD/MM/YYYY).";
        }
        return false;
    }

    if (!is_valid_date(raw_date)) {
        if (out_error != nullptr) {
            *out_error = "Ngày không hợp lệ! Vui lòng nhập đúng định dạng DD/MM/YYYY (VD: 10/12/2026).";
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
            *out_error = "Số tiền không hợp lệ! Chỉ được nhập số dương lớn hơn 0 (không nhập chữ/ký tự lạ).";
        }
        return false;
    }

    if (is_blank_string(category)) {
        if (out_error != nullptr) {
            *out_error = "Vui lòng chọn danh mục giao dịch.";
        }
        return false;
    }

    if (is_blank_string(raw_note)) {
        if (out_error != nullptr) {
            *out_error = "Vui lòng nhập ghi chú mô tả cho giao dịch.";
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
