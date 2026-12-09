#include "storage.h"
#include "transaction.h"
#include "validation.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

static bool nearly_equal(double a, double b) {
    return std::fabs(a - b) < 1e-6;
}

// Test 1: Them giao dich
static void test_add_transaction() {
    AppState state;
    init_app_state(&state);

    int id1 = add_transaction(&state, "10/12/2026", TX_INCOME, "Lương", 15000000.0, "Lương tháng 12", "");
    int id2 = add_transaction(&state, "10/12/2026", TX_EXPENSE, "Ăn uống", 65000.0, "Cơm trưa", "bill_com.jpg");

    assert(id1 == 1);
    assert(id2 == 2);
    assert(state.next_id == 3);
    assert(state.transactions.size() == 2);
    assert(state.transactions[0].type == TX_INCOME);
    assert(state.transactions[1].category == "Ăn uống");
    assert(state.transactions[1].image_file == "bill_com.jpg");

    std::cout << "[PASS] 1. test_add_transaction\n";
}

// Test 2: Xoa giao dich theo ID
static void test_delete_transaction_by_id() {
    AppState state;
    init_app_state(&state);

    int id1 = add_transaction(&state, "05/12/2026", TX_EXPENSE, "Di chuyển", 45000.0, "Đổ xăng", "");
    int id2 = add_transaction(&state, "06/12/2026", TX_EXPENSE, "Học tập", 200000.0, "Mua sách C++", "sach.png");

    // Gia lap dang sua giao dich id1 roi xoa no
    assert(begin_edit_transaction(&state, id1));
    assert(state.editing_id == id1);

    assert(delete_transaction_by_id(&state, id1));
    assert(state.transactions.size() == 1);
    assert(state.transactions[0].id == id2);
    assert(state.editing_id == -1);

    // Xoa ID khong ton tai phai tra ve false
    assert(!delete_transaction_by_id(&state, 999));
    assert(state.transactions.size() == 1);

    std::cout << "[PASS] 2. test_delete_transaction_by_id\n";
}

// Test 3: Sua giao dich theo ID
static void test_update_transaction() {
    AppState state;
    init_app_state(&state);

    int id = add_transaction(&state, "08/12/2026", TX_EXPENSE, "Ăn uống", 40000.0, "Bún bò", "");
    assert(begin_edit_transaction(&state, id));
    assert(std::string(state.form_date) == "08/12/2026");
    assert(std::string(state.form_note) == "Bún bò");

    bool ok = update_transaction(
        &state,
        id,
        "09/12/2026",
        TX_EXPENSE,
        "Mua sắm",
        180000.0,
        "Mua áo khoác",
        "hoa_don_ao.jpg"
    );
    assert(ok);

    const Transaction* updated = find_transaction_by_id(&state, id);
    assert(updated != nullptr);
    assert(updated->date == "09/12/2026");
    assert(updated->category == "Mua sắm");
    assert(nearly_equal(updated->amount, 180000.0));
    assert(updated->note == "Mua áo khoác");
    assert(updated->image_file == "hoa_don_ao.jpg");

    // Sua ID khong ton tai phai tra ve false
    assert(!update_transaction(&state, 777, "09/12/2026", TX_INCOME, "Lương", 1000.0, "Test", ""));

    std::cout << "[PASS] 3. test_update_transaction\n";
}

// Test 4: Validation (so am, bang 0, chu cai/ky tu la, bo trong, ngay hop le & nam nhuan)
static void test_validation() {
    double parsed = 0.0;
    std::string err;

    // Truong hop hop le (ca ngay nhuan 29/02/2024)
    assert(validate_transaction_input("29/02/2024", "125000", "Ăn uống", "Cà phê sáng", &parsed, &err));
    assert(nearly_equal(parsed, 125000.0));
    assert(err.empty());

    // Loi so am & bang 0
    assert(!validate_transaction_input("10/12/2026", "-50000", "Ăn uống", "Test âm", &parsed, &err));
    assert(!err.empty());
    assert(!validate_transaction_input("10/12/2026", "0", "Ăn uống", "Test 0", &parsed, &err));

    // Loi chu cai va ky tu la trong so tien
    assert(!validate_transaction_input("10/12/2026", "50k", "Ăn uống", "Test chữ", &parsed, &err));
    assert(!validate_transaction_input("10/12/2026", "abc", "Ăn uống", "Test chữ", &parsed, &err));
    assert(!validate_transaction_input("10/12/2026", "12.3.4", "Ăn uống", "Hai dấu chấm", &parsed, &err));

    // Loi bo trong thong tin bat buoc
    assert(!validate_transaction_input("", "50000", "Ăn uống", "Thiếu ngày", &parsed, &err));
    assert(!validate_transaction_input("10/12/2026", "   ", "Ăn uống", "Thiếu tiền", &parsed, &err));
    assert(!validate_transaction_input("10/12/2026", "50000", "Ăn uống", "   ", &parsed, &err));
    assert(!validate_transaction_input("10/12/2026", "50000", "", "Thiếu danh mục", &parsed, &err));

    // Loi ngay khong hop le (khong phai nam nhuan, thang > 12, sai dinh dang)
    assert(!validate_transaction_input("29/02/2025", "50000", "Ăn uống", "Không nhuận", &parsed, &err));
    assert(!validate_transaction_input("31/04/2026", "50000", "Ăn uống", "Tháng 4 có 30 ngày", &parsed, &err));
    assert(!validate_transaction_input("10-12-2026", "50000", "Ăn uống", "Sai dấu gạch", &parsed, &err));

    std::cout << "[PASS] 4. test_validation\n";
}

// Test 5: Tinh tong Thu/Chi/So du theo thang & Tong chi rieng theo ngay dang chon
static void test_monthly_and_daily_summary() {
    AppState state;
    init_app_state(&state);

    // Giao dich thang 12/2026
    add_transaction(&state, "01/12/2026", TX_INCOME, "Lương", 12000000.0, "Lương tháng 12", "");
    add_transaction(&state, "10/12/2026", TX_INCOME, "Khác", 500000.0, "Thưởng nóng", "");
    add_transaction(&state, "10/12/2026", TX_EXPENSE, "Ăn uống", 80000.0, "Ăn trưa", "");
    add_transaction(&state, "10/12/2026", TX_EXPENSE, "Di chuyển", 35000.0, "Gửi xe + xăng", "");
    add_transaction(&state, "15/12/2026", TX_EXPENSE, "Mua sắm", 400000.0, "Mua giày", "");

    // Giao dich thang khac (11/2026) - khong duoc tinh vao thang 12/2026
    add_transaction(&state, "10/11/2026", TX_INCOME, "Lương", 9000000.0, "Lương tháng 11", "");
    add_transaction(&state, "10/11/2026", TX_EXPENSE, "Ăn uống", 999000.0, "Tiệc tháng 11", "");

    SummaryStats stats = calculate_monthly_summary(&state, 12, 2026, "10/12/2026");
    assert(nearly_equal(stats.total_income, 12500000.0));
    assert(nearly_equal(stats.total_expense, 515000.0));
    assert(nearly_equal(stats.balance, 11985000.0));
    assert(stats.income_count == 2);
    assert(stats.expense_count == 3);

    // Chi tinh tong CHI cua ngay 10/12/2026 (80k + 35k = 115k, khong tinh 500k thu)
    assert(nearly_equal(stats.selected_day_expense, 115000.0));
    assert(stats.selected_day_expense_count == 2);

    // Kiem tra danh dau hoat dong tren lich
    DayActivity days[32];
    calculate_month_day_activities(&state, 12, 2026, days);
    assert(days[10].has_income && days[10].has_expense);
    assert(days[10].tx_count == 3);
    assert(days[15].has_expense && !days[15].has_income);
    assert(days[20].tx_count == 0);

    std::cout << "[PASS] 5. test_monthly_and_daily_summary\n";
}

// Test 6: Loc theo danh muc, loai, tu khoa tieng Viet & loc ngay dang chon
static void test_filter_and_search() {
    AppState state;
    init_app_state(&state);

    add_transaction(&state, "05/12/2026", TX_EXPENSE, "Ăn uống", 55000.0, "Phở bò sáng", "");
    add_transaction(&state, "10/12/2026", TX_EXPENSE, "Ăn uống", 70000.0, "Cơm tấm sườn", "com_tam.jpg");
    add_transaction(&state, "10/12/2026", TX_EXPENSE, "Học tập", 300000.0, "Khóa học C++17", "");
    add_transaction(&state, "12/12/2026", TX_INCOME, "Lương", 10000000.0, "Nhận lương", "");

    // Loc theo danh muc "An uong" (index 0 trong kCategories -> filter index = 1)
    FilterOptions opts;
    opts.keyword = "";
    opts.type_filter = FILTER_TYPE_ALL;
    opts.category_index = find_category_index("Ăn uống") + 1;
    opts.only_selected_month = true;
    opts.only_selected_day = false;
    opts.view_month = 12;
    opts.view_year = 2026;
    opts.selected_date = "10/12/2026";

    std::vector<Transaction> food_list = filter_transactions(&state, &opts);
    assert(food_list.size() == 2);
    // Kiem tra sap xep ngay moi nhat len dau (10/12 truoc 05/12)
    assert(food_list[0].date == "10/12/2026");
    assert(food_list[1].date == "05/12/2026");

    // Tim kiem tieng Viet khong phan biet hoa/thuong ("ăn" khop "Ăn uống")
    opts.category_index = 0;
    opts.keyword = "ăn";
    std::vector<Transaction> vn_search = filter_transactions(&state, &opts);
    assert(vn_search.size() == 2);

    // Loc rieng ngay dang chon tren lich (10/12/2026)
    opts.keyword = "";
    opts.only_selected_day = true;
    std::vector<Transaction> day_list = filter_transactions(&state, &opts);
    assert(day_list.size() == 2);

    // Loc chi Thu
    opts.only_selected_day = false;
    opts.type_filter = FILTER_TYPE_INCOME;
    std::vector<Transaction> inc_list = filter_transactions(&state, &opts);
    assert(inc_list.size() == 1);
    assert(inc_list[0].category == "Lương");

    std::cout << "[PASS] 6. test_filter_and_search\n";
}

// Test 7: Luu va doc lai file monny_data.csv (bao gom cot ten file anh & ky tu dac biet CSV)
static void test_csv_save_and_load() {
    const std::string temp_csv = "test_monny_data_tmp.csv";

    AppState writer_state;
    init_app_state(&writer_state);
    writer_state.data_file_path = temp_csv;

    add_transaction(
        &writer_state,
        "10/12/2026",
        TX_EXPENSE,
        "Ăn uống",
        95000.0,
        "Ăn trưa, trà sữa \"full topping\"",
        "hoadon_trasua_1012.png"
    );
    add_transaction(
        &writer_state,
        "11/12/2026",
        TX_INCOME,
        "Lương",
        14500000.0,
        "Lương tháng 12",
        ""
    );

    assert(save_transactions_csv(&writer_state));

    // Nap lai vao 1 AppState moi hoan toan
    AppState reader_state;
    init_app_state(&reader_state);
    reader_state.data_file_path = temp_csv;

    assert(load_transactions_csv(&reader_state));
    assert(reader_state.transactions.size() == 2);
    assert(reader_state.next_id == 3);

    const Transaction& t0 = reader_state.transactions[0];
    assert(t0.id == 1);
    assert(t0.date == "10/12/2026");
    assert(t0.type == TX_EXPENSE);
    assert(t0.category == "Ăn uống");
    assert(nearly_equal(t0.amount, 95000.0));
    assert(t0.note == "Ăn trưa, trà sữa \"full topping\"");
    assert(t0.image_file == "hoadon_trasua_1012.png");

    const Transaction& t1 = reader_state.transactions[1];
    assert(t1.id == 2);
    assert(t1.type == TX_INCOME);
    assert(t1.image_file.empty());

    std::remove(temp_csv.c_str());
    std::cout << "[PASS] 7. test_csv_save_and_load\n";
}

// Test 8: Thong ke chi tieu theo tung danh muc trong thang
static void test_monthly_category_breakdown() {
    AppState state;
    init_app_state(&state);

    add_transaction(&state, "02/12/2026", TX_EXPENSE, "Ăn uống", 300000.0, "Liên hoan", "");
    add_transaction(&state, "04/12/2026", TX_EXPENSE, "Ăn uống", 100000.0, "Cà phê", "");
    add_transaction(&state, "05/12/2026", TX_EXPENSE, "Học tập", 600000.0, "Mua tài liệu", "");
    add_transaction(&state, "06/12/2026", TX_INCOME, "Lương", 5000000.0, "Thu nhập", "");

    std::vector<CategoryStat> cat_stats = calculate_monthly_category_expenses(&state, 12, 2026);
    assert(!cat_stats.empty());
    // Danh muc chi nhieu nhat phai dung dau: Hoc tap (600k = 60%), tiep theo An uong (400k = 40%)
    assert(cat_stats[0].category == "Học tập");
    assert(nearly_equal(cat_stats[0].total_amount, 600000.0));
    assert(nearly_equal(cat_stats[0].percentage, 60.0));

    assert(cat_stats[1].category == "Ăn uống");
    assert(nearly_equal(cat_stats[1].total_amount, 400000.0));
    assert(nearly_equal(cat_stats[1].percentage, 40.0));
    assert(cat_stats[1].tx_count == 2);

    std::cout << "[PASS] 8. test_monthly_category_breakdown\n";
}

// Test 9: Xuat bao cao thang ra file .txt
static void test_export_monthly_report_txt() {
    const std::string temp_report = "test_bao_cao_12_2026.txt";

    AppState state;
    init_app_state(&state);
    add_transaction(&state, "10/12/2026", TX_INCOME, "Lương", 10000000.0, "Lương chính", "");
    add_transaction(&state, "10/12/2026", TX_EXPENSE, "Ăn uống", 120000.0, "Lẩu tối", "lau_1012.jpg");

    assert(export_monthly_report_txt(&state, 12, 2026, temp_report));

    std::ifstream ifs(temp_report.c_str(), std::ios::binary);
    assert(ifs.is_open());
    std::ostringstream buffer;
    buffer << ifs.rdbuf();
    std::string content = buffer.str();
    ifs.close();

    assert(content.find("Tháng 12/2026") != std::string::npos);
    assert(content.find("10.000.000 đ") != std::string::npos);
    assert(content.find("120.000 đ") != std::string::npos);
    assert(content.find("lau_1012.jpg") != std::string::npos);

    std::remove(temp_report.c_str());
    std::cout << "[PASS] 9. test_export_monthly_report_txt\n";
}

int main() {
    std::cout << "====================================================\n";
    std::cout << "  KIEM THU TU DONG EXPENSE TRACKER (PROCEDURAL C++)\n";
    std::cout << "====================================================\n";

    test_add_transaction();
    test_delete_transaction_by_id();
    test_update_transaction();
    test_validation();
    test_monthly_and_daily_summary();
    test_filter_and_search();
    test_csv_save_and_load();
    test_monthly_category_breakdown();
    test_export_monthly_report_txt();

    std::cout << "====================================================\n";
    std::cout << "  TAT CA 9/9 TEST CASE DEU DAT!\n";
    std::cout << "====================================================\n";
    return 0;
}
