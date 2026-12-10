#include "storage.h"

#include "validation.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace {

constexpr const char* kUtf8Bom = "\xEF\xBB\xBF";

std::string strip_utf8_bom(const std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        return line.substr(3);
    }
    return line;
}

std::string strip_trailing_cr(const std::string& line) {
    return (!line.empty() && line.back() == '\r') ? line.substr(0, line.size() - 1) : line;
}

// Escape truong CSV theo RFC-4180 (ho tro dau phay, dau ngoac kep)
std::string csv_escape_field(const std::string& field) {
    bool needs_quotes = (field.find_first_of(",\"\n\r") != std::string::npos);
    if (!needs_quotes) {
        return field;
    }

    std::string escaped;
    escaped.reserve(field.size() + 4);
    escaped.push_back('"');
    for (char ch : field) {
        if (ch == '"') {
            escaped += "\"\"";
        } else if (ch == '\n' || ch == '\r') {
            escaped.push_back(' ');
        } else {
            escaped.push_back(ch);
        }
    }
    escaped.push_back('"');
    return escaped;
}

// Tach 1 dong CSV co ho tro truong bao boi dau ngoac kep
std::vector<std::string> csv_parse_line(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool in_quotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (in_quotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    in_quotes = false;
                }
            } else {
                current.push_back(ch);
            }
        } else if (ch == '"') {
            in_quotes = true;
        } else if (ch == ',') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }

    fields.push_back(current);
    return fields;
}

bool parse_transaction_type(const std::string& raw, TransactionType* out_type) {
    std::string lower = utf8_to_lower_vietnamese(trim_string(raw));
    if (lower == "income" || lower == "thu" || lower == "1") {
        *out_type = TX_INCOME;
        return true;
    }
    if (lower == "expense" || lower == "chi" || lower == "0") {
        *out_type = TX_EXPENSE;
        return true;
    }
    return false;
}

bool parse_csv_row(const std::string& line, int fallback_id, Transaction* out_tx) {
    std::vector<std::string> cols = csv_parse_line(line);
    if (cols.size() < 6) {
        return false;
    }

    int id = std::atoi(cols[0].c_str());
    if (id <= 0) {
        id = fallback_id;
    }

    std::string date = trim_string(cols[1]);
    TransactionType type = TX_EXPENSE;
    double amount = 0.0;
    if (!is_valid_date(date) ||
        !parse_transaction_type(cols[2], &type) ||
        !parse_positive_amount(cols[4], &amount)) {
        return false;
    }

    std::string category = trim_string(cols[3]);
    out_tx->id = id;
    out_tx->date = date;
    out_tx->type = type;
    out_tx->category = category.empty() ? "Khác" : category;
    out_tx->amount = amount;
    out_tx->note = cols[5];
    out_tx->image_file = (cols.size() >= 7) ? trim_string(cols[6]) : "";
    return true;
}

} // namespace

bool load_transactions_csv(AppState* state) {
    if (state == nullptr || state->data_file_path.empty()) {
        return false;
    }

    std::ifstream ifs(state->data_file_path.c_str(), std::ios::binary);
    if (!ifs.is_open()) {
        return true; // Chua co file trong lan mo dau tien
    }

    state->transactions.clear();
    int max_id = 0;
    std::string line;
    bool is_first_line = true;

    while (std::getline(ifs, line)) {
        line = strip_trailing_cr(line);
        if (is_first_line) {
            line = strip_utf8_bom(line);
            is_first_line = false;
            if (utf8_to_lower_vietnamese(trim_string(line)).rfind("id,", 0) == 0) {
                continue;
            }
        }

        if (is_blank_string(line)) {
            continue;
        }

        Transaction tx = {};
        if (parse_csv_row(line, max_id + 1, &tx)) {
            state->transactions.push_back(tx);
            if (tx.id > max_id) {
                max_id = tx.id;
            }
        }
    }

    state->next_id = max_id + 1;
    return true;
}

bool save_transactions_csv(const AppState* state) {
    if (state == nullptr || state->data_file_path.empty()) {
        return false;
    }

    std::ofstream ofs(state->data_file_path.c_str(), std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        return false;
    }

    ofs << kUtf8Bom << "id,date,type,category,amount,note,image_file\n";
    for (const Transaction& tx : state->transactions) {
        ofs << tx.id << ','
            << csv_escape_field(tx.date) << ','
            << (tx.type == TX_INCOME ? "INCOME" : "EXPENSE") << ','
            << csv_escape_field(tx.category) << ','
            << format_amount_plain(tx.amount) << ','
            << csv_escape_field(tx.note) << ','
            << csv_escape_field(tx.image_file) << '\n';
    }

    ofs.flush();
    return ofs.good();
}

bool export_monthly_report_txt(
    const AppState* state,
    int month,
    int year,
    const std::string& output_path
) {
    if (state == nullptr || output_path.empty()) {
        return false;
    }

    std::ofstream ofs(output_path.c_str(), std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        return false;
    }

    std::string selected_date = get_selected_date_string(state);
    SummaryStats summary = calculate_monthly_summary(state, month, year, selected_date);
    std::vector<CategoryStat> cat_stats = calculate_monthly_category_expenses(state, month, year);

    FilterOptions month_filter = {};
    month_filter.only_selected_month = true;
    month_filter.view_month = month;
    month_filter.view_year = year;
    month_filter.selected_date = selected_date;
    std::vector<Transaction> month_txs = filter_transactions(state, &month_filter);

    char month_label[16];
    std::snprintf(month_label, sizeof(month_label), "%02d/%04d", month, year);

    ofs << kUtf8Bom
        << "======================================================================\n"
        << "              BÁO CÁO QUẢN LÝ THU CHI CÁ NHÂN (MONNY)                 \n"
        << "======================================================================\n"
        << "Kỳ báo cáo : Tháng " << month_label << "\n"
        << "Ngày xuất  : " << get_today_date_string() << "\n"
        << "Tổng số GD : " << month_txs.size() << " giao dịch ("
        << summary.income_count << " Thu, " << summary.expense_count << " Chi)\n\n"
        << "----------------------------------------------------------------------\n"
        << "1. TỔNG QUAN TÀI CHÍNH THÁNG " << month_label << "\n"
        << "----------------------------------------------------------------------\n"
        << "  + Tổng Thu tháng : " << format_currency_vnd(summary.total_income) << "\n"
        << "  - Tổng Chi tháng : " << format_currency_vnd(summary.total_expense) << "\n"
        << "  = Số Dư hiện tại : " << format_currency_vnd(summary.balance) << "\n\n"
        << "----------------------------------------------------------------------\n"
        << "2. THỐNG KÊ CHI TIÊU THEO DANH MỤC\n"
        << "----------------------------------------------------------------------\n";

    bool has_cat_expense = false;
    for (const CategoryStat& cs : cat_stats) {
        if (cs.tx_count == 0) {
            continue;
        }
        has_cat_expense = true;
        char pct_buf[16];
        std::snprintf(pct_buf, sizeof(pct_buf), "%.1f%%", cs.percentage);
        ofs << "  - " << cs.category << " (" << cs.tx_count << " GD): "
            << format_currency_vnd(cs.total_amount) << " [" << pct_buf << "]\n";
    }
    if (!has_cat_expense) {
        ofs << "  (Chưa có khoản chi tiêu nào trong tháng này)\n";
    }

    ofs << "\n----------------------------------------------------------------------\n"
        << "3. DANH SÁCH GIAO DỊCH CHI TIẾT\n"
        << "----------------------------------------------------------------------\n";

    if (month_txs.empty()) {
        ofs << "  (Không có giao dịch nào trong tháng " << month_label << ")\n";
    } else {
        for (const Transaction& tx : month_txs) {
            bool is_inc = (tx.type == TX_INCOME);
            ofs << "  #" << tx.id
                << " | " << tx.date
                << " | " << (is_inc ? "Thu" : "Chi")
                << " | " << tx.category
                << " | " << (is_inc ? "+" : "-") << format_currency_vnd(tx.amount)
                << " | Ghi chú: " << tx.note
                << " | Ảnh: " << (tx.image_file.empty() ? "Không có" : tx.image_file) << "\n";
        }
    }
    ofs << "======================================================================\n";

    ofs.flush();
    return ofs.good();
}
