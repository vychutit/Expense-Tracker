#ifndef UI_H
#define UI_H

#include "imgui.h"
#include "transaction.h"

struct UiFonts {
    ImFont* regular;
    ImFont* bold;
    ImFont* title;
};

// Cau hinh giao dien mau sac, bo goc, padding hien dai
void setup_ui_style();

// Nap font he thong Windows co ho tro day ky tu tieng Viet
void load_vietnamese_fonts(UiFonts* fonts);

// Cac ham ve tung khu vuc giao dien (Lập trình hướng thủ tục)
void render_summary_section(const AppState* state, const UiFonts* fonts);
void render_form_section(AppState* state, const UiFonts* fonts);
void render_table_section(const AppState* state, const UiFonts* fonts);

// Ham ve cua so chinh toan man hinh
void render_main_window(AppState* state, const UiFonts* fonts);

#endif // UI_H
