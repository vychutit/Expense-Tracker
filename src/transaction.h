#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <cstddef>
#include <string>
#include <vector>

enum TransactionType {
    TX_EXPENSE = 0, // Chi
    TX_INCOME = 1   // Thu
};

struct Transaction {
    int id;
    std::string date;       // Dinh dang DD/MM/YYYY
    TransactionType type;   // TX_EXPENSE hoac TX_INCOME
    std::string category;   // An uong, Di chuyen, Hoc tap, Mua sam, Luong, Khac
    double amount;          // So tien (VND)
    std::string note;       // Ghi chu
    std::string image_file; // Ten file anh hoa don (co the de trong)
};

struct SummaryStats {
    double total_income;
    double total_expense;
    double balance;
    double selected_day_expense;
};

struct AppState {
    // Danh sach giao dich trong bo nho
    std::vector<Transaction> transactions;
    int next_id;

    // Trang thai Form nhap lieu (dung char buffer cho ImGui::InputText)
    int form_type;             // 0 = Chi, 1 = Thu
    char form_date[16];        // DD/MM/YYYY
    int form_category_index;   // Chi so danh muc dang chon
    char form_amount[32];      // Chuoi so tien nhap tu form
    char form_note[256];       // Ghi chu giao dich
    char form_image_file[256]; // Ten file anh hoa don

    // Thong bao phan hoi tren giao dien
    std::string error_message;
    std::string status_message;

    // Duong dan file du lieu (dung day du tu Version 2.0)
    std::string data_file_path;
};

// Danh muc mac dinh
int get_category_count();
const char* get_category_name(int index);
int find_category_index(const std::string& category_name);

// Tien ich dinh dang va chuoi
std::string get_today_date_string();
std::string format_currency_vnd(double amount);
void copy_string_to_buffer(const std::string& src, char* dst, std::size_t dst_size);

// Quan ly trang thai ung dung (Version 1.0 MVP)
void init_app_state(AppState* state);
void reset_form(AppState* state);

// Nghiep vu giao dich va thong ke (Version 1.0 MVP)
int add_transaction(
    AppState* state,
    const std::string& date,
    TransactionType type,
    const std::string& category,
    double amount,
    const std::string& note,
    const std::string& image_file
);

SummaryStats calculate_overall_summary(const AppState* state);

#endif // TRANSACTION_H
