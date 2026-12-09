#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <cstddef>
#include <string>
#include <vector>

enum TransactionType {
    TX_EXPENSE = 0, // Chi
    TX_INCOME = 1   // Thu
};

enum FilterTypeOption {
    FILTER_TYPE_ALL = 0,
    FILTER_TYPE_INCOME = 1,
    FILTER_TYPE_EXPENSE = 2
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
    int income_count;
    int expense_count;
    int selected_day_expense_count;
};

struct DayActivity {
    bool has_income;
    bool has_expense;
    double income_total;
    double expense_total;
    int tx_count;
};

struct CategoryStat {
    std::string category;
    double total_amount;
    double percentage;
    int tx_count;
};

struct FilterOptions {
    std::string keyword;
    int type_filter;          // FILTER_TYPE_ALL / INCOME / EXPENSE
    int category_index;       // 0 = Tat ca, 1..N = danh muc (index - 1)
    bool only_selected_month; // Loc theo view_month/view_year
    bool only_selected_day;   // Loc rieng ngay dang chon tren lich
    int view_month;
    int view_year;
    std::string selected_date; // DD/MM/YYYY
};

struct AppState {
    // Danh sach giao dich trong bo nho
    std::vector<Transaction> transactions;
    int next_id;

    // Trang thai Lich & Thang/Nam dang xem
    int view_month;
    int view_year;
    int selected_day;
    int selected_month;
    int selected_year;

    // Trang thai Form Them / Sua giao dich
    int editing_id;            // -1 neu dang Them moi, > 0 neu dang Sua
    int form_type;             // 0 = Chi, 1 = Thu
    char form_date[16];        // DD/MM/YYYY
    int form_category_index;   // Chi so danh muc dang chon
    char form_amount[32];      // Chuoi so tien nhap tu form
    char form_note[256];       // Ghi chu giao dich
    char form_image_file[256]; // Ten file anh hoa don

    // Trang thai Tim kiem & Bo loc
    char search_query[128];
    int filter_type;              // 0 = Tat ca, 1 = Thu, 2 = Chi
    int filter_category_index;    // 0 = Tat ca, 1..6 = danh muc
    bool filter_only_selected_month;
    bool filter_only_selected_day;

    // Trang thai Popup xac nhan xoa
    int pending_delete_id;
    bool open_delete_popup;

    // Thong bao phan hoi tren giao dien
    std::string error_message;
    std::string status_message;

    // Duong dan file CSV luu tru tu dong
    std::string data_file_path;
};

// Danh muc mac dinh
int get_category_count();
const char* get_category_name(int index);
int find_category_index(const std::string& category_name);

// Tien ich ngay gio & dinh dang tien te
void get_today_dmy(int* out_day, int* out_month, int* out_year);
std::string get_today_date_string();
std::string format_currency_vnd(double amount);
std::string format_amount_plain(double amount);
void copy_string_to_buffer(const std::string& src, char* dst, std::size_t dst_size);

// Quan ly trang thai ung dung & dieu huong lich
void init_app_state(AppState* state);
void reset_form(AppState* state);
void reset_filters(AppState* state);
void select_calendar_date(AppState* state, int day, int month, int year, bool sync_form_date);
void change_view_month(AppState* state, int delta_months);
void jump_to_today(AppState* state);

// Nghiep vu CRUD giao dich
int add_transaction(
    AppState* state,
    const std::string& date,
    TransactionType type,
    const std::string& category,
    double amount,
    const std::string& note,
    const std::string& image_file
);

const Transaction* find_transaction_by_id(const AppState* state, int id);

bool update_transaction(
    AppState* state,
    int id,
    const std::string& date,
    TransactionType type,
    const std::string& category,
    double amount,
    const std::string& note,
    const std::string& image_file
);

bool delete_transaction_by_id(AppState* state, int id);
bool begin_edit_transaction(AppState* state, int id);
void cancel_edit_transaction(AppState* state);

// Thong ke theo thang, theo ngay va theo tung danh muc
SummaryStats calculate_monthly_summary(
    const AppState* state,
    int month,
    int year,
    const std::string& selected_date
);

void calculate_month_day_activities(
    const AppState* state,
    int month,
    int year,
    DayActivity out_days[32]
);

std::vector<CategoryStat> calculate_monthly_category_expenses(
    const AppState* state,
    int month,
    int year
);

// Tim kiem & Loc da dieu kien
FilterOptions build_filter_options_from_state(const AppState* state);
std::vector<Transaction> filter_transactions(
    const AppState* state,
    const FilterOptions* options
);

#endif // TRANSACTION_H
