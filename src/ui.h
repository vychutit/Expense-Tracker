#ifndef UI_H
#define UI_H

#include "imgui.h"
#include "transaction.h"

struct UiFonts {
    ImFont* regular;
    ImFont* small_font;
    ImFont* bold;
    ImFont* title;
};

// Cau hinh theme hien dai (mau sac, padding, bo goc)
void setup_ui_style();

// Nap font he thong Windows ho tro day ky tu tieng Viet
void load_vietnamese_fonts(UiFonts* fonts);

// Cac ham ve tung khu vuc giao dien (Lap trinh huong thu tuc)
void render_header_bar(AppState* state, const UiFonts* fonts);
void render_summary_section(const AppState* state, const UiFonts* fonts);
void render_calendar_section(AppState* state, const UiFonts* fonts);
void render_form_section(AppState* state, const UiFonts* fonts);
void render_filter_section(AppState* state, std::size_t shown_count);
void render_table_section(AppState* state, const std::vector<Transaction>& visible_txs);
void render_category_stats_section(const AppState* state, const UiFonts* fonts);
void render_delete_confirm_popup(AppState* state);

// Ham ve toan bo cua so ung dung
void render_main_window(AppState* state, const UiFonts* fonts);

#endif // UI_H
