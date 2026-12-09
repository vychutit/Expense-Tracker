#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>

// Cat khoang trang hai dau chuoi
std::string trim_string(const std::string& input);

// Kiem tra chuoi rong hoac chi gom khoang trang
bool is_blank_string(const std::string& input);

// Chuyen chuoi UTF-8 tieng Viet ve chu thuong de tim kiem khong phan biet hoa/thuong
std::string utf8_to_lower_vietnamese(const std::string& input);

// Tien ich lich va kiem tra ngay thang DD/MM/YYYY
bool is_leap_year(int year);
int days_in_month(int month, int year);
int day_of_week_monday0(int day, int month, int year); // 0 = T2, ..., 6 = CN
std::string format_date_dmy(int day, int month, int year);

bool parse_date_dmy(const std::string& date_str, int* out_day, int* out_month, int* out_year);
bool is_valid_date(const std::string& date_str);

// Kiem tra va chuyen chuoi so tien sang so thuc duong (> 0)
bool parse_positive_amount(const std::string& raw_amount, double* out_amount);

// Kiem tra toan bo du lieu giao dich truoc khi Them / Sua
bool validate_transaction_input(
    const std::string& raw_date,
    const std::string& raw_amount,
    const std::string& category,
    const std::string& raw_note,
    double* out_amount,
    std::string* out_error
);

#endif // VALIDATION_H
