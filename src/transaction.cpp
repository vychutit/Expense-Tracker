#include "transaction.h"

#include "validation.h"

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

int date_sort_key(const std::string& date_str) {
    int d = 0;
    int m = 0;
    int y = 0;
    if (!parse_date_dmy(date_str, &d, &m, &y)) {
        return 0;
    }
    return y * 10000 + m * 100 + d;
}

bool is_transaction_newer(const Transaction& a, const Transaction& b) {
    int key_a = date_sort_key(a.date);
    int key_b = date_sort_key(b.date);
    if (key_a != key_b) {
        return key_a > key_b;
    }
    return a.id > b.id;
}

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

void get_today_dmy(int* out_day, int* out_month, int* out_year) {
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

    if (out_day != nullptr) {
        *out_day = local_tm.tm_mday;
    }
    if (out_month != nullptr) {
        *out_month = local_tm.tm_mon + 1;
    }
    if (out_year != nullptr) {
        *out_year = local_tm.tm_year + 1900;
    }
}

std::string get_today_date_string() {
    int d = 1;
    int m = 1;
    int y = 2026;
    get_today_dmy(&d, &m, &y);
    return format_date_dmy(d, m, y);
}

std::string format_currency_vnd(double amount) {
    long long rounded = std::llround(amount);
    bool is_negative = (rounded < 0);
    unsigned long long abs_value = is_negative
        ? static_cast<unsigned long long>(-(rounded + 1)) + 1ULL
        : static_cast<unsigned long long>(rounded);

    std::string digits = std::to_string(abs_value);
    std::string reversed;
    int count = 0;

    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; --i) {
        if (count > 0 && count % 3 == 0) {
            reversed.push_back('.');
        }
        reversed.push_back(digits[static_cast<std::size_t>(i)]);
        ++count;
    }

    std::string result;
    if (is_negative) {
        result.push_back('-');
    }
    for (int i = static_cast<int>(reversed.size()) - 1; i >= 0; --i) {
        result.push_back(reversed[static_cast<std::size_t>(i)]);
    }
    result += " đ";
    return result;
}

std::string format_amount_plain(double amount) {
    double rounded = std::round(amount);
    char buffer[64];
    if (std::fabs(amount - rounded) < 1e-6) {
        std::snprintf(buffer, sizeof(buffer), "%.0f", rounded);
    } else {
        std::snprintf(buffer, sizeof(buffer), "%.2f", amount);
    }
    return std::string(buffer);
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

    int d = 1;
    int m = 1;
    int y = 2026;
    get_today_dmy(&d, &m, &y);

    state->view_month = m;
    state->view_year = y;
    state->selected_day = d;
    state->selected_month = m;
    state->selected_year = y;

    state->editing_id = -1;
    state->pending_delete_id = -1;
    state->open_delete_popup = false;

    reset_filters(state);

    std::string today = format_date_dmy(d, m, y);
    copy_string_to_buffer(today, state->form_date, sizeof(state->form_date));
    reset_form(state);
}

void reset_form(AppState* state) {
    if (state == nullptr) {
        return;
    }

    state->editing_id = -1;
    state->form_type = TX_EXPENSE;
    state->form_category_index = 0;
    state->form_amount[0] = '\0';
    state->form_note[0] = '\0';
    state->form_image_file[0] = '\0';
    state->error_message.clear();
    state->status_message.clear();

    std::string selected = format_date_dmy(
        state->selected_day,
        state->selected_month,
        state->selected_year
    );
    copy_string_to_buffer(selected, state->form_date, sizeof(state->form_date));
}

void reset_filters(AppState* state) {
    if (state == nullptr) {
        return;
    }

    state->search_query[0] = '\0';
    state->filter_type = FILTER_TYPE_ALL;
    state->filter_category_index = 0;
    state->filter_only_selected_month = true;
    state->filter_only_selected_day = false;
}

void select_calendar_date(AppState* state, int day, int month, int year, bool sync_form_date) {
    if (state == nullptr) {
        return;
    }

    if (year < 1900) {
        year = 1900;
    } else if (year > 2100) {
        year = 2100;
    }
    if (month < 1) {
        month = 1;
    } else if (month > 12) {
        month = 12;
    }

    int max_day = days_in_month(month, year);
    if (day < 1) {
        day = 1;
    } else if (day > max_day) {
        day = max_day;
    }

    state->view_month = month;
    state->view_year = year;
    state->selected_day = day;
    state->selected_month = month;
    state->selected_year = year;

    if (sync_form_date) {
        std::string formatted = format_date_dmy(day, month, year);
        copy_string_to_buffer(formatted, state->form_date, sizeof(state->form_date));
    }
}

void change_view_month(AppState* state, int delta_months) {
    if (state == nullptr) {
        return;
    }

    int total_months = (state->view_year * 12 + (state->view_month - 1)) + delta_months;
    int new_year = total_months / 12;
    int new_month = (total_months % 12) + 1;

    if (new_month <= 0) {
        new_month += 12;
        new_year -= 1;
    }
    if (new_year < 1900) {
        new_year = 1900;
        new_month = 1;
    } else if (new_year > 2100) {
        new_year = 2100;
        new_month = 12;
    }

    bool sync_form = (state->editing_id < 0);
    select_calendar_date(state, state->selected_day, new_month, new_year, sync_form);
}

void jump_to_today(AppState* state) {
    if (state == nullptr) {
        return;
    }

    int d = 1;
    int m = 1;
    int y = 2026;
    get_today_dmy(&d, &m, &y);
    select_calendar_date(state, d, m, y, state->editing_id < 0);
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
    tx.date = trim_string(date);
    tx.type = type;
    tx.category = trim_string(category);
    tx.amount = amount;
    tx.note = trim_string(note);
    tx.image_file = trim_string(image_file);

    state->transactions.push_back(tx);
    state->next_id += 1;
    return tx.id;
}

const Transaction* find_transaction_by_id(const AppState* state, int id) {
    if (state == nullptr) {
        return nullptr;
    }

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        if (state->transactions[i].id == id) {
            return &state->transactions[i];
        }
    }
    return nullptr;
}

bool update_transaction(
    AppState* state,
    int id,
    const std::string& date,
    TransactionType type,
    const std::string& category,
    double amount,
    const std::string& note,
    const std::string& image_file
) {
    if (state == nullptr) {
        return false;
    }

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        if (state->transactions[i].id == id) {
            state->transactions[i].date = trim_string(date);
            state->transactions[i].type = type;
            state->transactions[i].category = trim_string(category);
            state->transactions[i].amount = amount;
            state->transactions[i].note = trim_string(note);
            state->transactions[i].image_file = trim_string(image_file);
            return true;
        }
    }
    return false;
}

bool delete_transaction_by_id(AppState* state, int id) {
    if (state == nullptr) {
        return false;
    }

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        if (state->transactions[i].id == id) {
            state->transactions.erase(state->transactions.begin() + static_cast<std::ptrdiff_t>(i));
            if (state->editing_id == id) {
                reset_form(state);
            }
            return true;
        }
    }
    return false;
}

bool begin_edit_transaction(AppState* state, int id) {
    if (state == nullptr) {
        return false;
    }

    const Transaction* tx = find_transaction_by_id(state, id);
    if (tx == nullptr) {
        return false;
    }

    state->editing_id = tx->id;
    state->form_type = static_cast<int>(tx->type);
    copy_string_to_buffer(tx->date, state->form_date, sizeof(state->form_date));
    state->form_category_index = find_category_index(tx->category);
    copy_string_to_buffer(format_amount_plain(tx->amount), state->form_amount, sizeof(state->form_amount));
    copy_string_to_buffer(tx->note, state->form_note, sizeof(state->form_note));
    copy_string_to_buffer(tx->image_file, state->form_image_file, sizeof(state->form_image_file));
    state->error_message.clear();
    state->status_message = "Đang chỉnh sửa giao dịch #" + std::to_string(tx->id) + ".";
    return true;
}

void cancel_edit_transaction(AppState* state) {
    if (state == nullptr) {
        return;
    }
    reset_form(state);
}

SummaryStats calculate_monthly_summary(
    const AppState* state,
    int month,
    int year,
    const std::string& selected_date
) {
    SummaryStats stats;
    stats.total_income = 0.0;
    stats.total_expense = 0.0;
    stats.balance = 0.0;
    stats.selected_day_expense = 0.0;
    stats.income_count = 0;
    stats.expense_count = 0;
    stats.selected_day_expense_count = 0;

    if (state == nullptr) {
        return stats;
    }

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        const Transaction& tx = state->transactions[i];
        int d = 0;
        int m = 0;
        int y = 0;
        if (!parse_date_dmy(tx.date, &d, &m, &y)) {
            continue;
        }

        if (m == month && y == year) {
            if (tx.type == TX_INCOME) {
                stats.total_income += tx.amount;
                stats.income_count += 1;
            } else {
                stats.total_expense += tx.amount;
                stats.expense_count += 1;
            }
        }

        if (tx.type == TX_EXPENSE && tx.date == selected_date) {
            stats.selected_day_expense += tx.amount;
            stats.selected_day_expense_count += 1;
        }
    }

    stats.balance = stats.total_income - stats.total_expense;
    return stats;
}

void calculate_month_day_activities(
    const AppState* state,
    int month,
    int year,
    DayActivity out_days[32]
) {
    for (int d = 0; d < 32; ++d) {
        out_days[d].has_income = false;
        out_days[d].has_expense = false;
        out_days[d].income_total = 0.0;
        out_days[d].expense_total = 0.0;
        out_days[d].tx_count = 0;
    }

    if (state == nullptr) {
        return;
    }

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        const Transaction& tx = state->transactions[i];
        int d = 0;
        int m = 0;
        int y = 0;
        if (!parse_date_dmy(tx.date, &d, &m, &y)) {
            continue;
        }

        if (m == month && y == year && d >= 1 && d <= 31) {
            out_days[d].tx_count += 1;
            if (tx.type == TX_INCOME) {
                out_days[d].has_income = true;
                out_days[d].income_total += tx.amount;
            } else {
                out_days[d].has_expense = true;
                out_days[d].expense_total += tx.amount;
            }
        }
    }
}

std::vector<CategoryStat> calculate_monthly_category_expenses(
    const AppState* state,
    int month,
    int year
) {
    std::vector<CategoryStat> stats;
    double month_total_expense = 0.0;

    for (int i = 0; i < kCategoryCount; ++i) {
        CategoryStat cs;
        cs.category = kCategories[i];
        cs.total_amount = 0.0;
        cs.percentage = 0.0;
        cs.tx_count = 0;
        stats.push_back(cs);
    }

    if (state == nullptr) {
        return stats;
    }

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        const Transaction& tx = state->transactions[i];
        if (tx.type != TX_EXPENSE) {
            continue;
        }

        int d = 0;
        int m = 0;
        int y = 0;
        if (!parse_date_dmy(tx.date, &d, &m, &y)) {
            continue;
        }

        if (m == month && y == year) {
            int cat_idx = find_category_index(tx.category);
            stats[static_cast<std::size_t>(cat_idx)].total_amount += tx.amount;
            stats[static_cast<std::size_t>(cat_idx)].tx_count += 1;
            month_total_expense += tx.amount;
        }
    }

    // Tinh ty le phan tram
    if (month_total_expense > 0.0) {
        for (std::size_t i = 0; i < stats.size(); ++i) {
            stats[i].percentage = (stats[i].total_amount / month_total_expense) * 100.0;
        }
    }

    // Sap xep giam dan theo tong so tien chi (Selection Sort huong thu tuc)
    for (std::size_t i = 0; i < stats.size(); ++i) {
        std::size_t max_idx = i;
        for (std::size_t j = i + 1; j < stats.size(); ++j) {
            if (stats[j].total_amount > stats[max_idx].total_amount) {
                max_idx = j;
            }
        }
        if (max_idx != i) {
            CategoryStat tmp = stats[i];
            stats[i] = stats[max_idx];
            stats[max_idx] = tmp;
        }
    }

    return stats;
}

FilterOptions build_filter_options_from_state(const AppState* state) {
    FilterOptions opts;
    opts.keyword = "";
    opts.type_filter = FILTER_TYPE_ALL;
    opts.category_index = 0;
    opts.only_selected_month = true;
    opts.only_selected_day = false;
    opts.view_month = 1;
    opts.view_year = 2026;
    opts.selected_date = "";

    if (state == nullptr) {
        return opts;
    }

    opts.keyword = trim_string(state->search_query);
    opts.type_filter = state->filter_type;
    opts.category_index = state->filter_category_index;
    opts.only_selected_month = state->filter_only_selected_month;
    opts.only_selected_day = state->filter_only_selected_day;
    opts.view_month = state->view_month;
    opts.view_year = state->view_year;
    opts.selected_date = format_date_dmy(
        state->selected_day,
        state->selected_month,
        state->selected_year
    );
    return opts;
}

std::vector<Transaction> filter_transactions(
    const AppState* state,
    const FilterOptions* options
) {
    std::vector<Transaction> result;
    if (state == nullptr) {
        return result;
    }

    std::string lower_kw = (options != nullptr)
        ? utf8_to_lower_vietnamese(trim_string(options->keyword))
        : "";

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        const Transaction& tx = state->transactions[i];

        if (options != nullptr) {
            // 1. Loc theo ngay dang chon tren lich (uu tien cao nhat)
            if (options->only_selected_day) {
                if (tx.date != options->selected_date) {
                    continue;
                }
            } else if (options->only_selected_month) {
                int d = 0;
                int m = 0;
                int y = 0;
                if (!parse_date_dmy(tx.date, &d, &m, &y)) {
                    continue;
                }
                if (m != options->view_month || y != options->view_year) {
                    continue;
                }
            }

            // 2. Loc theo loai (Tat ca / Thu / Chi)
            if (options->type_filter == FILTER_TYPE_INCOME && tx.type != TX_INCOME) {
                continue;
            }
            if (options->type_filter == FILTER_TYPE_EXPENSE && tx.type != TX_EXPENSE) {
                continue;
            }

            // 3. Loc theo danh muc (0 = Tat ca, 1..N = kCategories[idx - 1])
            if (options->category_index > 0) {
                const char* target_cat = get_category_name(options->category_index - 1);
                if (tx.category != target_cat) {
                    continue;
                }
            }

            // 4. Tim kiem theo tu khoa (trong Ghi chu, Danh muc hoac Ten anh hoa don)
            if (!lower_kw.empty()) {
                std::string note_lower = utf8_to_lower_vietnamese(tx.note);
                std::string cat_lower = utf8_to_lower_vietnamese(tx.category);
                std::string img_lower = utf8_to_lower_vietnamese(tx.image_file);

                bool match =
                    (note_lower.find(lower_kw) != std::string::npos) ||
                    (cat_lower.find(lower_kw) != std::string::npos) ||
                    (img_lower.find(lower_kw) != std::string::npos);

                if (!match) {
                    continue;
                }
            }
        }

        result.push_back(tx);
    }

    // Sap xep theo ngay moi nhat len tren (Insertion Sort huong thu tuc)
    for (std::size_t i = 1; i < result.size(); ++i) {
        Transaction key = result[i];
        std::size_t j = i;
        while (j > 0 && is_transaction_newer(key, result[j - 1])) {
            result[j] = result[j - 1];
            --j;
        }
        result[j] = key;
    }

    return result;
}
