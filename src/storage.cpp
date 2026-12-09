#include "storage.h"

#include "validation.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

namespace {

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
    if (!line.empty() && line[line.size() - 1] == '\r') {
        return line.substr(0, line.size() - 1);
    }
    return line;
}

// Escape mot truong CSV theo chuan RFC-4180 (ho tro dau phay, dau ngoac kep)
std::string csv_escape_field(const std::string& field) {
    bool needs_quotes = false;
    for (std::size_t i = 0; i < field.size(); ++i) {
        char ch = field[i];
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') {
            needs_quotes = true;
            break;
        }
    }

    if (!needs_quotes) {
        return field;
    }

    std::string escaped;
    escaped.push_back('"');
    for (std::size_t i = 0; i < field.size(); ++i) {
        if (field[i] == '"') {
            escaped.push_back('"');
            escaped.push_back('"');
        } else if (field[i] == '\n' || field[i] == '\r') {
            escaped.push_back(' ');
        } else {
            escaped.push_back(field[i]);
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
        } else {
            if (ch == '"') {
                in_quotes = true;
            } else if (ch == ',') {
                fields.push_back(current);
                current.clear();
            } else {
                current.push_back(ch);
            }
        }
    }

    fields.push_back(current);
    return fields;
}

bool parse_transaction_type(const std::string& raw, TransactionType* out_type) {
    std::string lower = utf8_to_lower_vietnamese(trim_string(raw));
    if (lower == "income" || lower == "thu" || lower == "1") {
        if (out_type != nullptr) {
            *out_type = TX_INCOME;
        }
        return true;
    }
    if (lower == "expense" || lower == "chi" || lower == "0") {
        if (out_type != nullptr) {
            *out_type = TX_EXPENSE;
        }
        return true;
    }
    return false;
}

} // namespace

bool load_transactions_csv(AppState* state) {
    if (state == nullptr || state->data_file_path.empty()) {
        return false;
    }

    std::ifstream ifs(state->data_file_path.c_str(), std::ios::binary);
    if (!ifs.is_open()) {
        // Lan dau mo app chua co file CSV la binh thuong
        return true;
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

            std::string trimmed_header = utf8_to_lower_vietnamese(trim_string(line));
            if (trimmed_header.rfind("id,", 0) == 0) {
                continue; // Bo qua dong tieu de
            }
        }

        if (is_blank_string(line)) {
            continue;
        }

        std::vector<std::string> cols = csv_parse_line(line);
        if (cols.size() < 6) {
            continue; // Bo qua dong hong de khong crash ung dung
        }

        int parsed_id = std::atoi(cols[0].c_str());
        if (parsed_id <= 0) {
            parsed_id = max_id + 1;
        }

        std::string parsed_date = trim_string(cols[1]);
        if (!is_valid_date(parsed_date)) {
            continue;
        }

        TransactionType parsed_type = TX_EXPENSE;
        if (!parse_transaction_type(cols[2], &parsed_type)) {
            continue;
        }

        std::string parsed_category = trim_string(cols[3]);
        if (parsed_category.empty()) {
            parsed_category = "Khác";
        }

        double parsed_amount = 0.0;
        if (!parse_positive_amount(cols[4], &parsed_amount)) {
            continue;
        }

        std::string parsed_note = cols[5];
        std::string parsed_image = (cols.size() >= 7) ? trim_string(cols[6]) : "";

        Transaction tx;
        tx.id = parsed_id;
        tx.date = parsed_date;
        tx.type = parsed_type;
        tx.category = parsed_category;
        tx.amount = parsed_amount;
        tx.note = parsed_note;
        tx.image_file = parsed_image;

        state->transactions.push_back(tx);
        if (parsed_id > max_id) {
            max_id = parsed_id;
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

    // Ghi UTF-8 BOM de mo bang Excel tren Windows hien thi dung tieng Viet
    ofs << "\xEF\xBB\xBF";
    ofs << "id,date,type,category,amount,note,image_file\n";

    for (std::size_t i = 0; i < state->transactions.size(); ++i) {
        const Transaction& tx = state->transactions[i];
        const char* type_str = (tx.type == TX_INCOME) ? "INCOME" : "EXPENSE";

        ofs << tx.id << ','
            << csv_escape_field(tx.date) << ','
            << type_str << ','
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

    std::string selected_date = format_date_dmy(
        state->selected_day,
        state->selected_month,
        state->selected_year
    );
    SummaryStats summary = calculate_monthly_summary(state, month, year, selected_date);
    std::vector<CategoryStat> cat_stats = calculate_monthly_category_expenses(state, month, year);

    FilterOptions month_filter;
    month_filter.keyword = "";
    month_filter.type_filter = FILTER_TYPE_ALL;
    month_filter.category_index = 0;
    month_filter.only_selected_month = true;
    month_filter.only_selected_day = false;
    month_filter.view_month = month;
    month_filter.view_year = year;
    month_filter.selected_date = selected_date;

    std::vector<Transaction> month_txs = filter_transactions(state, &month_filter);

    // UTF-8 BOM de Notepad Windows doc dung dau tieng Viet
    ofs << "\xEF\xBB\xBF";
    ofs << "======================================================================\n";
    ofs << "              BÁO CÁO QUẢN LÝ THU CHI CÁ NHÂN (MONNY)                 \n";
    ofs << "======================================================================\n";

    char month_label[32];
    std::snprintf(month_label, sizeof(month_label), "%02d/%04d", month, year);

    ofs << "Kỳ báo cáo : Tháng " << month_label << "\n";
    ofs << "Ngày xuất  : " << get_today_date_string() << "\n";
    ofs << "Tổng số GD : " << month_txs.size() << " giao dịch ("
        << summary.income_count << " Thu, "
        << summary.expense_count << " Chi)\n\n";

    ofs << "----------------------------------------------------------------------\n";
    ofs << "1. TỔNG QUAN TÀI CHÍNH THÁNG " << month_label << "\n";
    ofs << "----------------------------------------------------------------------\n";
    ofs << "  + Tổng Thu tháng : " << format_currency_vnd(summary.total_income) << "\n";
    ofs << "  - Tổng Chi tháng : " << format_currency_vnd(summary.total_expense) << "\n";
    ofs << "  = Số Dư hiện tại : " << format_currency_vnd(summary.balance) << "\n\n";

    ofs << "----------------------------------------------------------------------\n";
    ofs << "2. THỐNG KÊ CHI TIÊU THEO DANH MỤC\n";
    ofs << "----------------------------------------------------------------------\n";
    bool has_cat_expense = false;
    for (std::size_t i = 0; i < cat_stats.size(); ++i) {
        if (cat_stats[i].tx_count > 0) {
            has_cat_expense = true;
            std::ostringstream pct_ss;
            pct_ss << std::fixed << std::setprecision(1) << cat_stats[i].percentage << "%";
            ofs << "  - " << cat_stats[i].category
                << " (" << cat_stats[i].tx_count << " GD): "
                << format_currency_vnd(cat_stats[i].total_amount)
                << " [" << pct_ss.str() << "]\n";
        }
    }
    if (!has_cat_expense) {
        ofs << "  (Chưa có khoản chi tiêu nào trong tháng này)\n";
    }
    ofs << "\n";

    ofs << "----------------------------------------------------------------------\n";
    ofs << "3. DANH SÁCH GIAO DỊCH CHI TIẾT\n";
    ofs << "----------------------------------------------------------------------\n";
    if (month_txs.empty()) {
        ofs << "  (Không có giao dịch nào trong tháng " << month_label << ")\n";
    } else {
        for (std::size_t i = 0; i < month_txs.size(); ++i) {
            const Transaction& tx = month_txs[i];
            std::string sign = (tx.type == TX_INCOME) ? "+" : "-";
            std::string type_text = (tx.type == TX_INCOME) ? "Thu" : "Chi";
            std::string img_text = tx.image_file.empty() ? "Không có" : tx.image_file;

            ofs << "  #" << tx.id
                << " | " << tx.date
                << " | " << type_text
                << " | " << tx.category
                << " | " << sign << format_currency_vnd(tx.amount)
                << " | Ghi chú: " << tx.note
                << " | Ảnh: " << img_text << "\n";
        }
    }
    ofs << "======================================================================\n";

    ofs.flush();
    return ofs.good();
}
