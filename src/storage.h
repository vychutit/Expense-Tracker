#ifndef STORAGE_H
#define STORAGE_H

#include "transaction.h"

#include <string>

// Doc toan bo danh sach giao dich tu file CSV (mac dinh monny_data.csv)
bool load_transactions_csv(AppState* state);

// Ghi toan bo danh sach giao dich (gom ca cot image_file) ra file CSV
bool save_transactions_csv(const AppState* state);

// Xuat bao cao tong hop va chi tiet giao dich theo thang ra file .txt
bool export_monthly_report_txt(
    const AppState* state,
    int month,
    int year,
    const std::string& output_path
);

#endif // STORAGE_H
