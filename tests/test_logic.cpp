#include "transaction.h"
#include "validation.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <string>

static bool nearly_equal(double a, double b) {
    return std::fabs(a - b) < 1e-6;
}

static void test_add_transaction() {
    AppState state;
    init_app_state(&state);

    int id1 = add_transaction(&state, "10/12/2026", TX_INCOME, "Lương", 15000000.0, "Lương tháng 12", "");
    int id2 = add_transaction(&state, "10/12/2026", TX_EXPENSE, "Ăn uống", 65000.0, "Cơm trưa", "bill_01.jpg");

    assert(id1 == 1);
    assert(id2 == 2);
    assert(state.transactions.size() == 2);
    assert(state.transactions[0].type == TX_INCOME);
    assert(state.transactions[1].image_file == "bill_01.jpg");
    std::cout << "[PASS] test_add_transaction\n";
}

static void test_overall_summary() {
    AppState state;
    init_app_state(&state);

    add_transaction(&state, "01/12/2026", TX_INCOME, "Lương", 10000000.0, "Lương cơ bản", "");
    add_transaction(&state, "02/12/2026", TX_INCOME, "Khác", 500000.0, "Thưởng", "");
    add_transaction(&state, "03/12/2026", TX_EXPENSE, "Ăn uống", 150000.0, "Ăn tối", "");
    add_transaction(&state, "04/12/2026", TX_EXPENSE, "Di chuyển", 50000.0, "Đổ xăng", "");

    SummaryStats stats = calculate_overall_summary(&state);
    assert(nearly_equal(stats.total_income, 10500000.0));
    assert(nearly_equal(stats.total_expense, 200000.0));
    assert(nearly_equal(stats.balance, 10300000.0));
    std::cout << "[PASS] test_overall_summary\n";
}

static void test_basic_validation() {
    double amount = 0.0;
    std::string err;

    // Hop le
    assert(validate_basic_transaction_input("10/12/2026", "250000", &amount, &err));
    assert(nearly_equal(amount, 250000.0));
    assert(err.empty());

    // Loi so am
    assert(!validate_basic_transaction_input("10/12/2026", "-10000", &amount, &err));
    assert(!err.empty());

    // Loi bang 0
    assert(!validate_basic_transaction_input("10/12/2026", "0", &amount, &err));

    // Loi chu cai / ky tu la
    assert(!validate_basic_transaction_input("10/12/2026", "50k", &amount, &err));
    assert(!validate_basic_transaction_input("10/12/2026", "abc", &amount, &err));

    // Loi rong
    assert(!validate_basic_transaction_input("10/12/2026", "   ", &amount, &err));
    assert(!validate_basic_transaction_input("", "50000", &amount, &err));

    std::cout << "[PASS] test_basic_validation\n";
}

static void test_currency_formatting() {
    assert(format_currency_vnd(0.0) == "0 đ");
    assert(format_currency_vnd(50000.0) == "50.000 đ");
    assert(format_currency_vnd(12500000.0) == "12.500.000 đ");
    assert(format_currency_vnd(-75000.0) == "-75.000 đ");
    std::cout << "[PASS] test_currency_formatting\n";
}

int main() {
    std::cout << "=== Chay kiem thu tu dong Version 1.0 (MVP) ===\n";
    test_add_transaction();
    test_overall_summary();
    test_basic_validation();
    test_currency_formatting();
    std::cout << "=== TAT CA TEST VERSION 1.0 DEU DAT (4/4) ===\n";
    return 0;
}
