#include "validation.h"

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace {

struct Utf8CasePair {
    std::string_view upper;
    std::string_view lower;
};

// Bang anh xa chu hoa -> chu thuong tieng Viet (UTF-8)
constexpr Utf8CasePair kVietnameseCaseTable[] = {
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

bool fail_with_error(std::string* out_error, const char* message) {
    if (out_error != nullptr) {
        *out_error = message;
    }
    return false;
}

} // namespace

int clamp_int(int value, int min_val, int max_val) {
    if (value < min_val) {
        return min_val;
    }
    if (value > max_val) {
        return max_val;
    }
    return value;
}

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
        for (const Utf8CasePair& pair : kVietnameseCaseTable) {
            std::size_t len = pair.upper.size();
            if (i + len <= input.size() && input.compare(i, len, pair.upper.data(), len) == 0) {
                out.append(pair.lower.data(), pair.lower.size());
                i += len;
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
    if (month < 1 || month > 12) {
        return 0;
    }
    static constexpr int kDaysPerMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (month == 2 && is_leap_year(year)) ? 29 : kDaysPerMonth[month - 1];
}

int day_of_week_monday0(int day, int month, int year) {
    // Thuat toan Sakamoto -> chuyen sang 0 = T2, ..., 6 = CN
    static constexpr int kOffsets[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = (month < 3) ? (year - 1) : year;
    int sunday0 = (y + y / 4 - y / 100 + y / 400 + kOffsets[month - 1] + day) % 7;
    return (sunday0 + 6) % 7;
}

std::string format_date_dmy(int day, int month, int year) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%02d/%02d/%04d", day, month, year);
    return buffer;
}

bool parse_date_dmy(const std::string& date_str, int* out_day, int* out_month, int* out_year) {
    std::string trimmed = trim_string(date_str);
    if (trimmed.size() != 10 || trimmed[2] != '/' || trimmed[5] != '/') {
        return false;
    }

    static constexpr int kDigitPos[8] = {0, 1, 3, 4, 6, 7, 8, 9};
    for (int pos : kDigitPos) {
        if (!std::isdigit(static_cast<unsigned char>(trimmed[static_cast<std::size_t>(pos)]))) {
            return false;
        }
    }

    int day = (trimmed[0] - '0') * 10 + (trimmed[1] - '0');
    int month = (trimmed[3] - '0') * 10 + (trimmed[4] - '0');
    int year = (trimmed[6] - '0') * 1000 + (trimmed[7] - '0') * 100 +
               (trimmed[8] - '0') * 10 + (trimmed[9] - '0');

    if (year < kMinYear || year > kMaxYear || month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > days_in_month(month, year)) {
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
    for (char c : trimmed) {
        unsigned char ch = static_cast<unsigned char>(c);
        if (std::isdigit(ch)) {
            ++digit_count;
        } else if (ch == '.' && dot_count == 0) {
            ++dot_count;
        } else {
            return false;
        }
    }

    if (digit_count == 0) {
        return false;
    }

    char* end_ptr = nullptr;
    double parsed = std::strtod(trimmed.c_str(), &end_ptr);
    if (end_ptr == nullptr || *end_ptr != '\0' || !std::isfinite(parsed) || parsed <= 0.0) {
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
        return fail_with_error(out_error, "Vui lòng nhập ngày giao dịch (định dạng DD/MM/YYYY).");
    }
    if (!is_valid_date(raw_date)) {
        return fail_with_error(out_error, "Ngày không hợp lệ! Vui lòng nhập đúng định dạng DD/MM/YYYY (VD: 10/12/2026).");
    }
    if (is_blank_string(raw_amount)) {
        return fail_with_error(out_error, "Vui lòng nhập số tiền giao dịch.");
    }

    double parsed_amount = 0.0;
    if (!parse_positive_amount(raw_amount, &parsed_amount)) {
        return fail_with_error(out_error, "Số tiền không hợp lệ! Chỉ được nhập số dương lớn hơn 0 (không nhập chữ/ký tự lạ).");
    }
    if (is_blank_string(category)) {
        return fail_with_error(out_error, "Vui lòng chọn danh mục giao dịch.");
    }
    if (is_blank_string(raw_note)) {
        return fail_with_error(out_error, "Vui lòng nhập ghi chú mô tả cho giao dịch.");
    }

    if (out_amount != nullptr) {
        *out_amount = parsed_amount;
    }
    if (out_error != nullptr) {
        out_error->clear();
    }
    return true;
}
