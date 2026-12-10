#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>

constexpr int kMinYear = 1900;
constexpr int kMaxYear = 2100;

int clamp_int(int value, int min_val, int max_val);

// Xu ly chuoi va ho tro tim kiem tieng Viet khong phan biet hoa/thuong
std::string trim_string(const std::string& input);
bool is_blank_string(const std::string& input);
std::string utf8_to_lower_vietnamese(const std::string& input);

// Tien ich lich va kiem tra ngay thang DD/MM/YYYY
bool is_leap_year(int year);
int days_in_month(int month, int year);
int day_of_week_monday0(int day, int month, int year); // 0 = T2, ..., 6 = CN
std::string format_date_dmy(int day, int month, int year);
bool parse_date_dmy(const std::string& date_str, int* out_day, int* out_month, int* out_year);
bool is_valid_date(const std::string& date_str);

// Kiem tra so tien duong (> 0) va toan bo du lieu giao dich
bool parse_positive_amount(const std::string& raw_amount, double* out_amount);
bool validate_transaction_input(
    const std::string& raw_date,
    const std::string& raw_amount,
    const std::string& category,
    const std::string& raw_note,
    double* out_amount,
    std::string* out_error
);

#endif // VALIDATION_H
