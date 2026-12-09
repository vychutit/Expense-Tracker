#include "transaction.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace {

const char* const kCategories[] = {
    "Ăn uống",
    "Di chuyển",
    "Học tập",
    "Mua sắm",
    "Lương",
    "Khác"
};

const int kCategoryCount = static_cast<int>(sizeof(kCategories) / sizeof(kCategories[0]));

} // namespace

int get_category_count() {
    return kCategoryCount;
}

const char* get_category_name(int index) {
    if (index < 0 || index >= kCategoryCount) {
        return kCategories[kCategoryCount - 1];
    }
    return kCategories[index];
}

int find_category_index(const std::string& category_name) {
    for (int i = 0; i < kCategoryCount; ++i) {
        if (category_name == kCategories[i]) {
            return i;
        }
    }
    return kCategoryCount - 1;
}

std::string get_today_date_string() {
    std::time_t now = std::time(nullptr);
    std::tm local_tm;
    std::memset(&local_tm, 0, sizeof(local_tm));

#if defined(_MSC_VER)
    localtime_s(&local_tm, &now);
#else
    std::tm* tmp = std::localtime(&now);
    if (tmp != nullptr) {
        local_tm = *tmp;
    }
#endif

    char buffer[16];
    std::snprintf(
        buffer,
        sizeof(buffer),
        "%02d/%02d/%04d",
        local_tm.tm_mday,
        local_tm.tm_mon + 1,
        local_tm.tm_year + 1900
    );
    return std::string(buffer);
}

std::string format_currency_vnd(double amount) {
    long long rounded = std::llround(amount);
    bool is_negative = (rounded < 0);
    unsigned long long abs_value = is_negative
        ? static_cast<unsigned long long>(-(rounded + 1)) + 1ULL
        : static_cast<unsigned long long>(rounded);

    std::string digits = std::to_string(abs_value);
    std::string formatted;
    int count = 0;

    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; --i) {
        if (count > 0 && count % 3 == 0) {
            formatted.push_back('.');
        }
        formatted.push_back(digits[static_cast<std::size_t>(i)]);
        ++count;
    }

    // Dao nguoc chuoi ket qua
    std::string result;
    if (is_negative) {
        result.push_back('-');
    }
    for (int i = static_cast<int>(formatted.size()) - 1; i >= 0; --i) {
        result.push_back(formatted[static_cast<std::size_t>(i)]);
    }
    result += " đ";
    return result;
}

void copy_string_to_buffer(const std::string& src, char* dst, std::size_t dst_size) {
    if (dst == nullptr || dst_size == 0) {
        return;
    }
    std::size_t copy_len = src.size();
    if (copy_len >= dst_size) {
        copy_len = dst_size - 1;
    }
    if (copy_len > 0) {
        std::memcpy(dst, src.data(), copy_len);
    }
    dst[copy_len] = '\0';
}

void init_app_state(AppState* state) {
    if (state == nullptr) {
        return;
    }

    state->transactions.clear();
    state->next_id = 1;
    state->data_file_path = "monny_data.csv";

    std::string today = get_today_date_string();
    copy_string_to_buffer(today, state->form_date, sizeof(state->form_date));

    reset_form(state);
}

void reset_form(AppState* state) {
    if (state == nullptr) {
        return;
    }

    state->form_type = TX_EXPENSE;
    state->form_category_index = 0;
    state->form_amount[0] = '\0';
    state->form_note[0] = '\0';
    state->form_image_file[0] = '\0';
    state->error_message.clear();
    state->status_message.clear();

    if (state->form_date[0] == '\0') {
        std::string today = get_today_date_string();
        copy_string_to_buffer(today, state->form_date, sizeof(state->form_date));
    }
}

int add_transaction(
    AppState* state,
    const std::string& date,
    TransactionType type,
    const std::string& category,
    double amount,
    const std::string& note,
    const std::string& image_file
) {
    if (state == nullptr) {
        return -1;
    }

    Transaction tx;
    tx.id = state->next_id;
    tx.date = date;
    tx.type = type;
    tx.category = category;
    tx.amount = amount;
    tx.note = note;
    tx.image_file = image_file;

    state->transactions.push_back(tx);
    state->next_id += 1;
    return tx.id;
}

SummaryStats calculate_overall_summary(const AppState* state) {
    SummaryStats stats;
    stats.total_income = 0.0;
    stats.total_expense = 0.0;
    stats.balance = 0.0;
    stats.selected_day_expense = 0.0;

    if (state == nullptr) {
        return stats;
    }

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        const Transaction& tx = state->transactions[i];
        if (tx.type == TX_INCOME) {
            stats.total_income += tx.amount;
        } else {
            stats.total_expense += tx.amount;
        }
    }

    stats.balance = stats.total_income - stats.total_expense;
    return stats;
}
