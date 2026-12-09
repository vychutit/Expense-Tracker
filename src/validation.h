#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>

// Cat khoang trang hai dau chuoi
std::string trim_string(const std::string& input);

// Kiem tra chuoi rong hoac chi gom khoang trang
bool is_blank_string(const std::string& input);

// Kiem tra va chuyen chuoi so tien sang so thuc duong (> 0)
bool parse_positive_amount(const std::string& raw_amount, double* out_amount);

// Kiem tra co ban du lieu form o Version 1.0 MVP
// (Version 2.0 se bo sung kiem tra ngay hop le theo lich & nam nhuan day du)
bool validate_basic_transaction_input(
    const std::string& raw_date,
    const std::string& raw_amount,
    double* out_amount,
    std::string* out_error
);

#endif // VALIDATION_H
