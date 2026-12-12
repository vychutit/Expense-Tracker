#ifndef UI_H
#define UI_H

#include "imgui.h"
#include "transaction.h"

#include <vector>

struct UiFonts {
    ImFont* regular;
    ImFont* small_font;
    ImFont* bold;
    ImFont* title;
    ImTextureID logo_texture;
};

// Cau hinh theme hien dai & nap font tieng Viet
void setup_ui_style();
void load_vietnamese_fonts(UiFonts* fonts);

// Cac ham ve 4 khu vuc chinh + cua so tong
void render_summary_section(const AppState* state, const UiFonts* fonts);
void render_calendar_section(AppState* state, const UiFonts* fonts);
void render_form_section(AppState* state, const UiFonts* fonts);
void render_table_section(AppState* state, const std::vector<Transaction>& visible_txs);
void render_main_window(AppState* state, const UiFonts* fonts);

#endif // UI_H
