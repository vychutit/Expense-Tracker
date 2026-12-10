#include "transaction.h"

#include "validation.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace {

constexpr const char* kCategories[] = {
    "Ăn uống",
    "Di chuyển",
    "Học tập",
    "Mua sắm",
    "Lương",
    "Khác"
};

constexpr int kCategoryCount = static_cast<int>(sizeof(kCategories) / sizeof(kCategories[0]));

int find_transaction_index(const AppState* state, int id) {
    if (state == nullptr) {
        return -1;
    }
    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        if (state->transactions[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void assign_transaction_fields(
    Transaction* tx,
    const std::string& date,
    TransactionType type,
    const std::string& category,
    double amount,
    const std::string& note,
    const std::string& image_file
) {
    tx->date = trim_string(date);
    tx->type = type;
    tx->category = trim_string(category);
    tx->amount = amount;
    tx->note = trim_string(note);
    tx->image_file = trim_string(image_file);
}

int date_sort_key(const std::string& date_str) {
    int d = 0, m = 0, y = 0;
    return parse_date_dmy(date_str, &d, &m, &y) ? (y * 10000 + m * 100 + d) : 0;
}

bool is_transaction_newer(const Transaction& a, const Transaction& b) {
    int key_a = date_sort_key(a.date);
    int key_b = date_sort_key(b.date);
    return (key_a != key_b) ? (key_a > key_b) : (a.id > b.id);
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
    std::tm local_tm = {};

#if defined(_MSC_VER)
    localtime_s(&local_tm, &now);
#else
    if (std::tm* tmp = std::localtime(&now)) {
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
    int d = 1, m = 1, y = 2026;
    get_today_dmy(&d, &m, &y);
    return format_date_dmy(d, m, y);
}

std::string get_selected_date_string(const AppState* state) {
    if (state == nullptr) {
        return "";
    }
    return format_date_dmy(state->selected_day, state->view_month, state->view_year);
}

std::string format_currency_vnd(double amount) {
    long long rounded = std::llround(amount);
    bool is_negative = (rounded < 0);
    unsigned long long abs_val = is_negative
        ? static_cast<unsigned long long>(-(rounded + 1)) + 1ULL
        : static_cast<unsigned long long>(rounded);

    std::string digits = std::to_string(abs_val);
    std::string result;
    result.reserve(digits.size() + digits.size() / 3 + 5);

    int count = 0;
    for (std::size_t i = digits.size(); i > 0; --i) {
        if (count > 0 && count % 3 == 0) {
            result.push_back('.');
        }
        result.push_back(digits[i - 1]);
        ++count;
    }
    if (is_negative) {
        result.push_back('-');
    }

    std::reverse(result.begin(), result.end());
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
    return buffer;
}

void copy_string_to_buffer(const std::string& src, char* dst, std::size_t dst_size) {
    if (dst == nullptr || dst_size == 0) {
        return;
    }
    std::size_t copy_len = (src.size() < dst_size) ? src.size() : (dst_size - 1);
    if (copy_len > 0) {
        std::memcpy(dst, src.data(), copy_len);
    }
    dst[copy_len] = '\0';
}

void set_app_feedback(AppState* state, bool is_error, const std::string& message) {
    if (state == nullptr) {
        return;
    }
    if (is_error) {
        state->error_message = message;
        state->status_message.clear();
    } else {
        state->status_message = message;
        state->error_message.clear();
    }
}

void init_app_state(AppState* state) {
    if (state == nullptr) {
        return;
    }

    state->transactions.clear();
    state->next_id = 1;
    state->data_file_path = "monny_data.csv";

    int d = 1, m = 1, y = 2026;
    get_today_dmy(&d, &m, &y);
    state->view_month = m;
    state->view_year = y;
    state->selected_day = d;

    state->pending_delete_id = -1;
    state->open_delete_popup = false;

    reset_filters(state);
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
    copy_string_to_buffer(get_selected_date_string(state), state->form_date, sizeof(state->form_date));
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

    year = clamp_int(year, kMinYear, kMaxYear);
    month = clamp_int(month, 1, 12);
    day = clamp_int(day, 1, days_in_month(month, year));

    state->view_month = month;
    state->view_year = year;
    state->selected_day = day;

    if (sync_form_date) {
        copy_string_to_buffer(format_date_dmy(day, month, year), state->form_date, sizeof(state->form_date));
    }
}

void change_view_month(AppState* state, int delta_months) {
    if (state == nullptr) {
        return;
    }

    int total = (state->view_year * 12 + (state->view_month - 1)) + delta_months;
    int min_total = kMinYear * 12;
    int max_total = kMaxYear * 12 + 11;
    total = clamp_int(total, min_total, max_total);

    int new_year = total / 12;
    int new_month = (total % 12) + 1;
    select_calendar_date(state, state->selected_day, new_month, new_year, state->editing_id < 0);
}

void jump_to_today(AppState* state) {
    if (state == nullptr) {
        return;
    }
    int d = 1, m = 1, y = 2026;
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

    Transaction tx = {};
    tx.id = state->next_id++;
    assign_transaction_fields(&tx, date, type, category, amount, note, image_file);
    state->transactions.push_back(tx);
    return tx.id;
}

const Transaction* find_transaction_by_id(const AppState* state, int id) {
    int idx = find_transaction_index(state, id);
    return (idx >= 0) ? &state->transactions[static_cast<std::size_t>(idx)] : nullptr;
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
    int idx = find_transaction_index(state, id);
    if (idx < 0) {
        return false;
    }
    assign_transaction_fields(
        &state->transactions[static_cast<std::size_t>(idx)],
        date,
        type,
        category,
        amount,
        note,
        image_file
    );
    return true;
}

bool delete_transaction_by_id(AppState* state, int id) {
    int idx = find_transaction_index(state, id);
    if (idx < 0) {
        return false;
    }

    state->transactions.erase(state->transactions.begin() + static_cast<std::ptrdiff_t>(idx));
    if (state->editing_id == id) {
        reset_form(state);
    }
    return true;
}

bool begin_edit_transaction(AppState* state, int id) {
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
    set_app_feedback(state, false, "Đang chỉnh sửa giao dịch #" + std::to_string(tx->id) + ".");
    return true;
}

SummaryStats calculate_monthly_summary(
    const AppState* state,
    int month,
    int year,
    const std::string& selected_date
) {
    SummaryStats stats = {};
    if (state == nullptr) {
        return stats;
    }

    for (const Transaction& tx : state->transactions) {
        int d = 0, m = 0, y = 0;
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
    std::memset(out_days, 0, sizeof(DayActivity) * 32);
    if (state == nullptr) {
        return;
    }

    for (const Transaction& tx : state->transactions) {
        int d = 0, m = 0, y = 0;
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
    stats.reserve(static_cast<std::size_t>(kCategoryCount));
    for (int i = 0; i < kCategoryCount; ++i) {
        stats.push_back({kCategories[i], 0.0, 0.0, 0});
    }

    if (state == nullptr) {
        return stats;
    }

    double month_total_expense = 0.0;
    for (const Transaction& tx : state->transactions) {
        if (tx.type != TX_EXPENSE) {
            continue;
        }
        int d = 0, m = 0, y = 0;
        if (parse_date_dmy(tx.date, &d, &m, &y) && m == month && y == year) {
            std::size_t idx = static_cast<std::size_t>(find_category_index(tx.category));
            stats[idx].total_amount += tx.amount;
            stats[idx].tx_count += 1;
            month_total_expense += tx.amount;
        }
    }

    if (month_total_expense > 0.0) {
        for (CategoryStat& cs : stats) {
            cs.percentage = (cs.total_amount / month_total_expense) * 100.0;
        }
    }

    // Sap xep giam dan theo tong chi (Selection Sort huong thu tuc)
    for (std::size_t i = 0; i < stats.size(); ++i) {
        std::size_t max_idx = i;
        for (std::size_t j = i + 1; j < stats.size(); ++j) {
            if (stats[j].total_amount > stats[max_idx].total_amount) {
                max_idx = j;
            }
        }
        if (max_idx != i) {
            std::swap(stats[i], stats[max_idx]);
        }
    }

    return stats;
}

FilterOptions build_filter_options_from_state(const AppState* state) {
    FilterOptions opts = {};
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
    opts.selected_date = get_selected_date_string(state);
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

    for (const Transaction& tx : state->transactions) {
        if (options != nullptr) {
            if (options->only_selected_day) {
                if (tx.date != options->selected_date) {
                    continue;
                }
            } else if (options->only_selected_month) {
                int d = 0, m = 0, y = 0;
                if (!parse_date_dmy(tx.date, &d, &m, &y) ||
                    m != options->view_month || y != options->view_year) {
                    continue;
                }
            }

            if ((options->type_filter == FILTER_TYPE_INCOME && tx.type != TX_INCOME) ||
                (options->type_filter == FILTER_TYPE_EXPENSE && tx.type != TX_EXPENSE)) {
                continue;
            }

            if (options->category_index > 0 &&
                tx.category != get_category_name(options->category_index - 1)) {
                continue;
            }

            if (!lower_kw.empty()) {
                bool matched =
                    utf8_to_lower_vietnamese(tx.note).find(lower_kw) != std::string::npos ||
                    utf8_to_lower_vietnamese(tx.category).find(lower_kw) != std::string::npos ||
                    utf8_to_lower_vietnamese(tx.image_file).find(lower_kw) != std::string::npos;
                if (!matched) {
                    continue;
                }
            }
        }

        result.push_back(tx);
    }

    std::sort(result.begin(), result.end(), is_transaction_newer);
    return result;
}
