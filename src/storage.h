#ifndef STORAGE_H
#define STORAGE_H

#include "transaction.h"

// Doc danh sach giao dich tu file CSV (hoan thien o Version 2.0)
bool load_transactions_csv(AppState* state);

// Ghi danh sach giao dich ra file CSV (hoan thien o Version 2.0)
bool save_transactions_csv(const AppState* state);

#endif // STORAGE_H
