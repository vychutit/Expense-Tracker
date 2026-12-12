#include "ui.h"

#include "storage.h"
#include "validation.h"

#include <cstdio>
#include <fstream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#endif

namespace {

struct ButtonPalette {
    ImVec4 bg;
    ImVec4 hover;
    ImVec4 active;
    ImVec4 text;
};

// Bang mau dung chung toan giao dien
const ImVec4 kColText      = ImVec4(0.10f, 0.14f, 0.22f, 1.0f);
const ImVec4 kColMuted     = ImVec4(0.44f, 0.50f, 0.60f, 1.0f);
const ImVec4 kColSubtle    = ImVec4(0.60f, 0.66f, 0.74f, 1.0f);
const ImVec4 kColWhite     = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
const ImVec4 kColIncome    = ImVec4(0.08f, 0.56f, 0.25f, 1.0f);
const ImVec4 kColExpense   = ImVec4(0.84f, 0.15f, 0.15f, 1.0f);
const ImVec4 kColPrimary   = ImVec4(0.14f, 0.37f, 0.88f, 1.0f);
const ImVec4 kColWarning   = ImVec4(0.82f, 0.45f, 0.02f, 1.0f);
const ImVec4 kColViolet    = ImVec4(0.47f, 0.22f, 0.84f, 1.0f);

const ButtonPalette kBtnPrimary = {
    ImVec4(0.15f, 0.39f, 0.92f, 1.0f),
    ImVec4(0.11f, 0.31f, 0.82f, 1.0f),
    ImVec4(0.08f, 0.25f, 0.70f, 1.0f),
    kColWhite
};

const ButtonPalette kBtnSuccess = {
    ImVec4(0.06f, 0.56f, 0.32f, 1.0f),
    ImVec4(0.05f, 0.46f, 0.26f, 1.0f),
    ImVec4(0.04f, 0.38f, 0.21f, 1.0f),
    kColWhite
};

const ButtonPalette kBtnDanger = {
    ImVec4(0.84f, 0.15f, 0.15f, 1.0f),
    ImVec4(0.72f, 0.11f, 0.11f, 1.0f),
    ImVec4(0.60f, 0.09f, 0.09f, 1.0f),
    kColWhite
};

const ButtonPalette kBtnNeutral = {
    ImVec4(0.90f, 0.93f, 0.96f, 1.0f),
    ImVec4(0.82f, 0.87f, 0.94f, 1.0f),
    ImVec4(0.75f, 0.81f, 0.90f, 1.0f),
    ImVec4(0.14f, 0.20f, 0.30f, 1.0f)
};

const ButtonPalette kBtnSoftBlue = {
    ImVec4(0.88f, 0.93f, 1.00f, 1.0f),
    ImVec4(0.77f, 0.86f, 1.00f, 1.0f),
    ImVec4(0.66f, 0.79f, 1.00f, 1.0f),
    ImVec4(0.10f, 0.31f, 0.76f, 1.0f)
};

const ButtonPalette kBtnSoftRed = {
    ImVec4(1.00f, 0.90f, 0.90f, 1.0f),
    ImVec4(0.98f, 0.78f, 0.78f, 1.0f),
    ImVec4(0.94f, 0.65f, 0.65f, 1.0f),
    ImVec4(0.80f, 0.13f, 0.13f, 1.0f)
};

bool styled_button(const char* label, const ImVec2& size, const ButtonPalette& palette) {
    ImGui::PushStyleColor(ImGuiCol_Button, palette.bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, palette.hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, palette.active);
    ImGui::PushStyleColor(ImGuiCol_Text, palette.text);
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return clicked;
}

void draw_styled_text(ImFont* font, const ImVec4& color, const char* text) {
    if (font != nullptr) {
        ImGui::PushFont(font);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
    if (font != nullptr) {
        ImGui::PopFont();
    }
}

void draw_color_legend(const char* label, ImU32 dot_col, const ImVec4& text_col) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    float line_h = ImGui::GetTextLineHeight();
    draw->AddCircleFilled(ImVec2(pos.x + 5.0f, pos.y + line_h * 0.5f + 2.0f), 4.0f, dot_col);
    ImGui::Dummy(ImVec2(11.0f, line_h));
    ImGui::SameLine(0.0f, 3.0f);
    draw_styled_text(nullptr, text_col, label);
}

const char* find_first_existing_file(const char* const* paths, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        std::ifstream ifs(paths[i], std::ios::binary);
        if (ifs.good()) {
            return paths[i];
        }
    }
    return nullptr;
}

// Callback chan truc tiep chu cai / ky tu la khi go vao o So tien
int filter_amount_chars_callback(ImGuiInputTextCallbackData* data) {
    if (data == nullptr) {
        return 0;
    }
    ImWchar ch = data->EventChar;
    return ((ch >= '0' && ch <= '9') || ch == '.') ? 0 : 1;
}

// Hop thoai Windows chon file anh hoa don (tra ve ten file UTF-8)
bool open_image_file_picker(std::string* out_filename) {
#ifdef _WIN32
    wchar_t file_buffer[MAX_PATH] = {};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFile = file_buffer;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter =
        L"Ảnh hóa đơn (*.png;*.jpg;*.jpeg;*.bmp;*.webp)\0*.png;*.jpg;*.jpeg;*.bmp;*.webp\0"
        L"Tất cả tệp (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrTitle = L"Chọn ảnh hóa đơn";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    if (!GetOpenFileNameW(&ofn)) {
        return false;
    }

    std::wstring full_path(file_buffer);
    std::size_t slash_pos = full_path.find_last_of(L"\\/");
    std::wstring base_name = (slash_pos == std::wstring::npos) ? full_path : full_path.substr(slash_pos + 1);

    int utf8_len = WideCharToMultiByte(
        CP_UTF8, 0, base_name.c_str(), static_cast<int>(base_name.size()), nullptr, 0, nullptr, nullptr
    );
    if (utf8_len <= 0) {
        return false;
    }

    std::string utf8_name(static_cast<std::size_t>(utf8_len), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, base_name.c_str(), static_cast<int>(base_name.size()), &utf8_name[0], utf8_len, nullptr, nullptr
    );
    if (out_filename != nullptr) {
        *out_filename = utf8_name;
    }
    return true;
#else
    (void)out_filename;
    return false;
#endif
}

ImVec4 get_category_bar_color(const std::string& category) {
    static const ImVec4 kPalette[6] = {
        ImVec4(0.95f, 0.45f, 0.17f, 1.0f), // An uong
        ImVec4(0.15f, 0.52f, 0.92f, 1.0f), // Di chuyen
        ImVec4(0.49f, 0.30f, 0.90f, 1.0f), // Hoc tap
        ImVec4(0.89f, 0.24f, 0.48f, 1.0f), // Mua sam
        ImVec4(0.09f, 0.64f, 0.32f, 1.0f), // Luong
        ImVec4(0.40f, 0.48f, 0.58f, 1.0f)  // Khac
    };
    return kPalette[find_category_index(category)];
}

void draw_summary_card(
    const char* id,
    const char* label,
    const std::string& value_text,
    const std::string& subtitle,
    const ImVec4& bg_color,
    const ImVec4& border_color,
    const ImVec4& accent_color,
    float width,
    const UiFonts* fonts
) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, bg_color);
    ImGui::PushStyleColor(ImGuiCol_Border, border_color);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 11.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));

    ImFont* small_f = (fonts != nullptr) ? fonts->small_font : nullptr;
    ImFont* bold_f = (fonts != nullptr) ? fonts->bold : nullptr;
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    if (ImGui::BeginChild(id, ImVec2(width, 104.0f), ImGuiChildFlags_Borders, flags)) {
        draw_styled_text(small_f, ImVec4(0.34f, 0.41f, 0.52f, 1.0f), label);
        ImGui::Spacing();
        draw_styled_text(bold_f, accent_color, value_text.c_str());
        ImGui::Spacing();
        draw_styled_text(small_f, kColMuted, subtitle.c_str());
    }
    ImGui::EndChild();

    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

void render_header_bar(AppState* state, const UiFonts* fonts) {
    ImFont* title_f = (fonts != nullptr) ? fonts->title : nullptr;
    float header_start_y = ImGui::GetCursorPosY();

    if (fonts != nullptr && fonts->logo_texture != 0) {
        ImGui::Image(fonts->logo_texture, ImVec2(32.0f, 32.0f));
        ImGui::SameLine(0.0f, 10.0f);
        ImGui::SetCursorPosY(header_start_y + 5.0f);
    }

    draw_styled_text(title_f, ImVec4(0.05f, 0.11f, 0.27f, 1.0f), "MONNY");
    ImGui::SameLine(0.0f, 6.0f);
    if (fonts != nullptr && fonts->logo_texture != 0) {
        ImGui::SetCursorPosY(header_start_y + 5.0f);
    }
    draw_styled_text(title_f, ImVec4(0.24f, 0.34f, 0.48f, 1.0f), "- Quản Lý Thu Chi Cá Nhân");

    float title_end_x = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;
    float right_start_x = ImGui::GetWindowWidth() - 516.0f - 16.0f;
    if (right_start_x > title_end_x + 16.0f) {
        ImGui::SameLine(right_start_x);
        ImGui::SetCursorPosY(header_start_y + 2.0f);
    } else {
        ImGui::Spacing();
    }

    if (styled_button("<##prev_month", ImVec2(28.0f, 0.0f), kBtnNeutral)) {
        change_view_month(state, -1);
    }
    ImGui::SameLine(0.0f, 5.0f);

    char month_preview[24];
    std::snprintf(month_preview, sizeof(month_preview), "Tháng %02d", state->view_month);
    ImGui::SetNextItemWidth(104.0f);
    if (ImGui::BeginCombo("##view_month_combo", month_preview)) {
        for (int m = 1; m <= 12; ++m) {
            char item_label[24];
            std::snprintf(item_label, sizeof(item_label), "Tháng %02d", m);
            bool selected = (state->view_month == m);
            if (ImGui::Selectable(item_label, selected)) {
                select_calendar_date(state, state->selected_day, m, state->view_year, state->editing_id < 0);
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine(0.0f, 5.0f);

    if (styled_button(">##next_month", ImVec2(28.0f, 0.0f), kBtnNeutral)) {
        change_view_month(state, 1);
    }
    ImGui::SameLine(0.0f, 8.0f);

    ImGui::SetNextItemWidth(96.0f);
    int year_val = state->view_year;
    if (ImGui::InputInt("##view_year_input", &year_val, 1, 1)) {
        year_val = clamp_int(year_val, kMinYear, kMaxYear);
        select_calendar_date(state, state->selected_day, state->view_month, year_val, state->editing_id < 0);
    }
    ImGui::SameLine(0.0f, 8.0f);

    if (styled_button("Hôm nay", ImVec2(76.0f, 0.0f), kBtnNeutral)) {
        jump_to_today(state);
    }
    ImGui::SameLine(0.0f, 8.0f);

    if (styled_button("Xuất báo cáo .txt", ImVec2(142.0f, 0.0f), kBtnSuccess)) {
        char report_name[64];
        std::snprintf(report_name, sizeof(report_name), "bao_cao_%02d_%04d.txt", state->view_month, state->view_year);
        if (export_monthly_report_txt(state, state->view_month, state->view_year, report_name)) {
            set_app_feedback(state, false, std::string("Đã xuất báo cáo thành công: ") + report_name);
        } else {
            set_app_feedback(state, true, std::string("Không thể ghi file báo cáo ") + report_name);
        }
    }
}

void handle_form_submit(AppState* state) {
    double parsed_amount = 0.0;
    std::string err_msg;
    std::string trimmed_date = trim_string(state->form_date);
    std::string cat_name = get_category_name(state->form_category_index);
    std::string trimmed_note = trim_string(state->form_note);
    std::string trimmed_img = trim_string(state->form_image_file);

    if (!validate_transaction_input(trimmed_date, state->form_amount, cat_name, trimmed_note, &parsed_amount, &err_msg)) {
        set_app_feedback(state, true, err_msg);
        return;
    }

    TransactionType tx_type = (state->form_type == TX_INCOME) ? TX_INCOME : TX_EXPENSE;
    int d = 1, m = 1, y = 2026;
    parse_date_dmy(trimmed_date, &d, &m, &y);

    bool is_editing = (state->editing_id > 0);
    int tx_id = state->editing_id;

    if (is_editing) {
        if (!update_transaction(state, tx_id, trimmed_date, tx_type, cat_name, parsed_amount, trimmed_note, trimmed_img)) {
            set_app_feedback(state, true, "Không tìm thấy giao dịch cần sửa.");
            return;
        }
    } else {
        tx_id = add_transaction(state, trimmed_date, tx_type, cat_name, parsed_amount, trimmed_note, trimmed_img);
    }

    bool saved = save_transactions_csv(state);
    select_calendar_date(state, d, m, y, false);
    reset_form(state);

    if (!saved) {
        set_app_feedback(state, true, "Đã lưu tạm trong bộ nhớ nhưng không thể ghi file monny_data.csv.");
    } else if (is_editing) {
        set_app_feedback(state, false, "Đã cập nhật giao dịch #" + std::to_string(tx_id) + " và lưu CSV.");
    } else {
        set_app_feedback(state, false, "Đã thêm giao dịch #" + std::to_string(tx_id) + " và tự động lưu CSV.");
    }
}

void render_filter_section(AppState* state, std::size_t shown_count) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
    if (ImGui::BeginChild("##filter_panel", ImVec2(0.0f, 84.0f), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar)) {
        float avail_w = ImGui::GetContentRegionAvail().x;
        float reset_w = 88.0f;
        float type_w = 128.0f;
        float cat_w = 152.0f;
        float search_w = avail_w - reset_w - type_w - cat_w - 24.0f;
        if (search_w < 130.0f) {
            search_w = 130.0f;
        }

        ImGui::SetNextItemWidth(search_w);
        ImGui::InputTextWithHint(
            "##search_input",
            "Tìm kiếm theo ghi chú, danh mục hoặc tên ảnh...",
            state->search_query,
            sizeof(state->search_query)
        );
        ImGui::SameLine(0.0f, 8.0f);

        static const char* const kTypeLabels[3] = {"Loại: Tất cả", "Chỉ Thu", "Chỉ Chi"};
        ImGui::SetNextItemWidth(type_w);
        if (ImGui::BeginCombo("##filter_type", kTypeLabels[state->filter_type])) {
            for (int i = 0; i < 3; ++i) {
                bool sel = (state->filter_type == i);
                if (ImGui::Selectable(kTypeLabels[i], sel)) {
                    state->filter_type = i;
                }
                if (sel) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine(0.0f, 8.0f);

        const char* cat_preview = (state->filter_category_index == 0)
            ? "Danh mục: Tất cả"
            : get_category_name(state->filter_category_index - 1);
        ImGui::SetNextItemWidth(cat_w);
        if (ImGui::BeginCombo("##filter_category", cat_preview)) {
            int cat_count = get_category_count();
            for (int i = 0; i <= cat_count; ++i) {
                const char* label = (i == 0) ? "Tất cả danh mục" : get_category_name(i - 1);
                bool sel = (state->filter_category_index == i);
                if (ImGui::Selectable(label, sel)) {
                    state->filter_category_index = i;
                }
                if (sel) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine(0.0f, 8.0f);

        if (styled_button("Đặt lại", ImVec2(reset_w, 0.0f), kBtnNeutral)) {
            reset_filters(state);
        }

        char day_chk[96];
        std::snprintf(day_chk, sizeof(day_chk), "Chỉ xem ngày đang chọn trên lịch (%s)",
                      get_selected_date_string(state).c_str());
        ImGui::Checkbox(day_chk, &state->filter_only_selected_day);
        ImGui::SameLine(0.0f, 18.0f);

        ImGui::BeginDisabled(state->filter_only_selected_day);
        char month_chk[64];
        std::snprintf(month_chk, sizeof(month_chk), "Trong tháng %02d/%04d", state->view_month, state->view_year);
        ImGui::Checkbox(month_chk, &state->filter_only_selected_month);
        ImGui::EndDisabled();

        char count_text[64];
        std::snprintf(count_text, sizeof(count_text), "Hiển thị %zu / %zu giao dịch", shown_count, state->transactions.size());
        float right_x = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(count_text).x;
        if (right_x > ImGui::GetCursorPosX() + 10.0f) {
            ImGui::SameLine();
            ImGui::SetCursorPosX(right_x);
            draw_styled_text(nullptr, kColMuted, count_text);
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void render_category_stats_section(const AppState* state, const UiFonts* fonts) {
    std::vector<CategoryStat> stats = calculate_monthly_category_expenses(state, state->view_month, state->view_year);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
    if (ImGui::BeginChild("##category_stats_panel", ImVec2(0.0f, 162.0f), ImGuiChildFlags_Borders)) {
        char title_buf[80];
        std::snprintf(title_buf, sizeof(title_buf), "Thống kê chi tiêu theo danh mục - Tháng %02d/%04d",
                      state->view_month, state->view_year);
        draw_styled_text((fonts != nullptr) ? fonts->title : nullptr, kColText, title_buf);
        ImGui::Separator();

        bool any_expense = (!stats.empty() && stats[0].tx_count > 0);
        if (!any_expense) {
            ImGui::Spacing();
            draw_styled_text(nullptr, kColMuted, "Chưa có khoản chi tiêu nào trong tháng này để thống kê theo danh mục.");
        } else {
            ImGuiTableFlags stat_flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoBordersInBody;
            if (ImGui::BeginTable("##cat_breakdown_table", 4, stat_flags)) {
                ImGui::TableSetupColumn("Danh mục", ImGuiTableColumnFlags_WidthFixed, 108.0f);
                ImGui::TableSetupColumn("Biểu đồ", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                ImGui::TableSetupColumn("Số tiền", ImGuiTableColumnFlags_WidthFixed, 128.0f);
                ImGui::TableSetupColumn("Tỷ lệ", ImGuiTableColumnFlags_WidthFixed, 66.0f);

                for (const CategoryStat& cs : stats) {
                    if (cs.tx_count == 0) {
                        continue;
                    }
                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%s (%d)", cs.category.c_str(), cs.tx_count);

                    ImGui::TableSetColumnIndex(1);
                    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, get_category_bar_color(cs.category));
                    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.92f, 0.94f, 0.97f, 1.0f));
                    ImGui::ProgressBar(static_cast<float>(cs.percentage / 100.0), ImVec2(-1.0f, 16.0f), "");
                    ImGui::PopStyleColor(2);

                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextUnformatted(format_currency_vnd(cs.total_amount).c_str());

                    ImGui::TableSetColumnIndex(3);
                    ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
                    ImGui::Text("%.1f%%", cs.percentage);
                    ImGui::PopStyleColor();
                }
                ImGui::EndTable();
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void render_delete_confirm_popup(AppState* state) {
    const char* popup_title = "Xác nhận xóa giao dịch";
    if (state->open_delete_popup) {
        ImGui::OpenPopup(popup_title);
        state->open_delete_popup = false;
    }

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(430.0f, 0.0f), ImGuiCond_Appearing);

    if (!ImGui::BeginPopupModal(popup_title, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        return;
    }

    const Transaction* tx = find_transaction_by_id(state, state->pending_delete_id);
    if (tx == nullptr) {
        ImGui::TextUnformatted("Giao dịch không còn tồn tại.");
        ImGui::Spacing();
        if (styled_button("Đóng", ImVec2(100.0f, 0.0f), kBtnNeutral)) {
            state->pending_delete_id = -1;
            ImGui::CloseCurrentPopup();
        }
    } else {
        ImGui::TextWrapped("Bạn có chắc chắn muốn xóa giao dịch sau không? Thao tác này không thể hoàn tác.");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Text("Mã GD    : #%d", tx->id);
        ImGui::Text("Ngày     : %s", tx->date.c_str());
        ImGui::Text("Loại     : %s", (tx->type == TX_INCOME) ? "Thu nhập" : "Chi tiêu");
        ImGui::Text("Danh mục : %s", tx->category.c_str());
        ImGui::Text("Số tiền  : %s", format_currency_vnd(tx->amount).c_str());
        ImGui::TextWrapped("Ghi chú  : %s", tx->note.c_str());

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (styled_button("Xác nhận xóa", ImVec2(140.0f, 34.0f), kBtnDanger)) {
            int del_id = state->pending_delete_id;
            if (delete_transaction_by_id(state, del_id)) {
                if (save_transactions_csv(state)) {
                    set_app_feedback(state, false, "Đã xóa giao dịch #" + std::to_string(del_id) + " và cập nhật CSV.");
                } else {
                    set_app_feedback(state, true, "Đã xóa nhưng không thể ghi lại monny_data.csv.");
                }
            }
            state->pending_delete_id = -1;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine(0.0f, 12.0f);

        if (styled_button("Hủy bỏ", ImVec2(110.0f, 34.0f), kBtnNeutral)) {
            state->pending_delete_id = -1;
            ImGui::CloseCurrentPopup();
        }
    }

    ImGui::EndPopup();
}

} // namespace

void setup_ui_style() {
    ImGui::StyleColorsLight();
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(16.0f, 14.0f);
    style.FramePadding = ImVec2(9.0f, 6.0f);
    style.ItemSpacing = ImVec2(8.0f, 7.0f);
    style.ItemInnerSpacing = ImVec2(6.0f, 5.0f);
    style.CellPadding = ImVec2(8.0f, 6.0f);

    style.WindowRounding = 0.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 8.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 6.0f;
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text] = kColText;
    c[ImGuiCol_TextDisabled] = kColMuted;
    c[ImGuiCol_WindowBg] = ImVec4(0.94f, 0.96f, 0.98f, 1.0f);
    c[ImGuiCol_ChildBg] = kColWhite;
    c[ImGuiCol_PopupBg] = kColWhite;
    c[ImGuiCol_Border] = ImVec4(0.84f, 0.88f, 0.93f, 1.0f);
    c[ImGuiCol_FrameBg] = ImVec4(0.98f, 0.99f, 1.00f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.92f, 0.96f, 1.00f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.86f, 0.92f, 1.00f, 1.0f);
    c[ImGuiCol_Button] = kBtnPrimary.bg;
    c[ImGuiCol_ButtonHovered] = kBtnPrimary.hover;
    c[ImGuiCol_ButtonActive] = kBtnPrimary.active;
    c[ImGuiCol_Header] = ImVec4(0.88f, 0.93f, 1.00f, 1.0f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.80f, 0.88f, 1.00f, 1.0f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.71f, 0.83f, 1.00f, 1.0f);
    c[ImGuiCol_TableHeaderBg] = ImVec4(0.93f, 0.95f, 0.98f, 1.0f);
    c[ImGuiCol_TableBorderStrong] = ImVec4(0.82f, 0.86f, 0.92f, 1.0f);
    c[ImGuiCol_TableBorderLight] = ImVec4(0.90f, 0.93f, 0.96f, 1.0f);
    c[ImGuiCol_TableRowBg] = kColWhite;
    c[ImGuiCol_TableRowBgAlt] = ImVec4(0.97f, 0.98f, 0.995f, 1.0f);
    c[ImGuiCol_CheckMark] = kBtnPrimary.bg;
    c[ImGuiCol_Separator] = ImVec4(0.87f, 0.90f, 0.94f, 1.0f);
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.08f, 0.12f, 0.20f, 0.45f);
}

void load_vietnamese_fonts(UiFonts* fonts) {
    if (fonts == nullptr) {
        return;
    }
    *fonts = {};

    ImGuiIO& io = ImGui::GetIO();
    const ImWchar* vn_ranges = io.Fonts->GetGlyphRangesVietnamese();

    static const char* const kRegularFonts[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/tahoma.ttf"
    };
    static const char* const kBoldFonts[] = {
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/tahomabd.ttf"
    };

    const char* regular_path = find_first_existing_file(kRegularFonts, 3);
    const char* bold_path = find_first_existing_file(kBoldFonts, 3);

    if (regular_path != nullptr) {
        fonts->regular = io.Fonts->AddFontFromFileTTF(regular_path, 17.0f, nullptr, vn_ranges);
        fonts->small_font = io.Fonts->AddFontFromFileTTF(regular_path, 14.5f, nullptr, vn_ranges);
    } else {
        fonts->regular = io.Fonts->AddFontDefault();
        fonts->small_font = fonts->regular;
    }

    const char* bold_source = (bold_path != nullptr) ? bold_path : regular_path;
    if (bold_source != nullptr) {
        fonts->bold = io.Fonts->AddFontFromFileTTF(bold_source, 23.0f, nullptr, vn_ranges);
        fonts->title = io.Fonts->AddFontFromFileTTF(bold_source, 20.0f, nullptr, vn_ranges);
    } else {
        fonts->bold = fonts->regular;
        fonts->title = fonts->regular;
    }

    if (fonts->regular != nullptr) {
        io.FontDefault = fonts->regular;
    }
}

void render_summary_section(const AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    std::string selected_date = get_selected_date_string(state);
    SummaryStats stats = calculate_monthly_summary(state, state->view_month, state->view_year, selected_date);

    float gap = 12.0f;
    float card_w = (ImGui::GetContentRegionAvail().x - gap * 3.0f) / 4.0f;
    if (card_w < 170.0f) {
        card_w = 170.0f;
    }

    char title[64], sub[64];

    // 1. Tong Thu Thang (Xanh la)
    std::snprintf(title, sizeof(title), "TỔNG THU (THÁNG %02d/%04d)", state->view_month, state->view_year);
    std::snprintf(sub, sizeof(sub), "%d khoản thu trong tháng", stats.income_count);
    draw_summary_card(
        "##card_income", title, format_currency_vnd(stats.total_income), sub,
        ImVec4(0.93f, 0.99f, 0.95f, 1.0f), ImVec4(0.68f, 0.91f, 0.76f, 1.0f), kColIncome, card_w, fonts
    );
    ImGui::SameLine(0.0f, gap);

    // 2. Tong Chi Thang (Do)
    std::snprintf(title, sizeof(title), "TỔNG CHI (THÁNG %02d/%04d)", state->view_month, state->view_year);
    std::snprintf(sub, sizeof(sub), "%d khoản chi trong tháng", stats.expense_count);
    draw_summary_card(
        "##card_expense", title, format_currency_vnd(stats.total_expense), sub,
        ImVec4(1.00f, 0.94f, 0.94f, 1.0f), ImVec4(0.97f, 0.75f, 0.75f, 1.0f), kColExpense, card_w, fonts
    );
    ImGui::SameLine(0.0f, gap);

    // 3. So Du Thang (Xanh duong / Vang cam)
    bool neg = (stats.balance < 0.0);
    draw_summary_card(
        "##card_balance", "SỐ DƯ HIỆN TẠI (THÁNG)", format_currency_vnd(stats.balance), "Tổng Thu - Tổng Chi",
        neg ? ImVec4(1.00f, 0.97f, 0.90f, 1.0f) : ImVec4(0.93f, 0.96f, 1.00f, 1.0f),
        neg ? ImVec4(0.96f, 0.82f, 0.52f, 1.0f) : ImVec4(0.71f, 0.83f, 0.98f, 1.0f),
        neg ? kColWarning : kColPrimary, card_w, fonts
    );
    ImGui::SameLine(0.0f, gap);

    // 4. Tong Chi Ngay Dang Chon Tren Lich
    std::snprintf(title, sizeof(title), "CHI NGÀY %s", selected_date.c_str());
    std::snprintf(sub, sizeof(sub), "%d khoản chi trong ngày chọn", stats.selected_day_expense_count);
    draw_summary_card(
        "##card_selected_day", title, format_currency_vnd(stats.selected_day_expense), sub,
        ImVec4(0.96f, 0.94f, 1.00f, 1.0f), ImVec4(0.81f, 0.74f, 0.97f, 1.0f), kColViolet, card_w, fonts
    );
}

void render_calendar_section(AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
    if (ImGui::BeginChild("##calendar_panel", ImVec2(0.0f, 258.0f), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar)) {
        char cal_header[48];
        std::snprintf(cal_header, sizeof(cal_header), "Lịch Tháng %02d/%04d", state->view_month, state->view_year);
        draw_styled_text((fonts != nullptr) ? fonts->title : nullptr, kColText, cal_header);

        ImGui::SameLine();
        ImFont* small_f = (fonts != nullptr) ? fonts->small_font : nullptr;
        if (small_f != nullptr) {
            ImGui::PushFont(small_f);
        }
        float right_x = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - 104.0f;
        if (right_x > ImGui::GetCursorPosX()) {
            ImGui::SetCursorPosX(right_x);
        }
        draw_color_legend("Thu", IM_COL32(22, 163, 74, 255), kColIncome);
        ImGui::SameLine(0.0f, 12.0f);
        draw_color_legend("Chi", IM_COL32(220, 38, 38, 255), kColExpense);
        if (small_f != nullptr) {
            ImGui::PopFont();
        }

        ImGui::Separator();

        DayActivity day_acts[32];
        calculate_month_day_activities(state, state->view_month, state->view_year, day_acts);

        int today_d = 1, today_m = 1, today_y = 2026;
        get_today_dmy(&today_d, &today_m, &today_y);

        int total_days = days_in_month(state->view_month, state->view_year);
        int first_col = day_of_week_monday0(1, state->view_month, state->view_year);
        static const char* const kWeekdays[7] = {"T2", "T3", "T4", "T5", "T6", "T7", "CN"};

        ImGuiTableFlags cal_flags = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoBordersInBody;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(3.0f, 2.5f));
        if (ImGui::BeginTable("##calendar_grid", 7, cal_flags)) {
            ImGui::TableNextRow();
            for (int c = 0; c < 7; ++c) {
                ImGui::TableSetColumnIndex(c);
                float col_w = ImGui::GetContentRegionAvail().x;
                float text_w = ImGui::CalcTextSize(kWeekdays[c]).x;
                if (col_w > text_w) {
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (col_w - text_w) * 0.5f);
                }
                draw_styled_text(nullptr, (c == 6) ? ImVec4(0.82f, 0.20f, 0.20f, 1.0f) : kColMuted, kWeekdays[c]);
            }

            int day = 1;
            for (int row = 0; row < 6 && day <= total_days; ++row) {
                ImGui::TableNextRow();
                for (int col = 0; col < 7; ++col) {
                    ImGui::TableSetColumnIndex(col);
                    if (row * 7 + col < first_col || day > total_days) {
                        ImGui::Dummy(ImVec2(0.0f, 28.0f));
                        continue;
                    }

                    int d = day++;
                    bool is_selected = (d == state->selected_day);
                    bool is_today = (d == today_d && state->view_month == today_m && state->view_year == today_y);
                    const DayActivity& act = day_acts[d];
                    bool has_tx = (act.tx_count > 0);

                    ButtonPalette day_style = {
                        ImVec4(0.97f, 0.98f, 0.995f, 1.0f),
                        ImVec4(0.89f, 0.93f, 1.00f, 1.0f),
                        ImVec4(0.80f, 0.87f, 1.00f, 1.0f),
                        (col == 6) ? ImVec4(0.76f, 0.18f, 0.18f, 1.0f) : kColText
                    };
                    if (is_selected) {
                        day_style = kBtnPrimary;
                    } else if (has_tx) {
                        if (act.has_income && act.has_expense) {
                            day_style.bg = ImVec4(0.93f, 0.94f, 1.00f, 1.0f);
                        } else if (act.has_income) {
                            day_style.bg = ImVec4(0.90f, 0.98f, 0.93f, 1.0f);
                        } else {
                            day_style.bg = ImVec4(1.00f, 0.93f, 0.93f, 1.0f);
                        }
                    }

                    char btn_label[24];
                    std::snprintf(btn_label, sizeof(btn_label), "%d##cal_d_%d", d, d);
                    if (styled_button(btn_label, ImVec2(-1.0f, 28.0f), day_style)) {
                        select_calendar_date(state, d, state->view_month, state->view_year, true);
                    }

                    ImVec2 rmin = ImGui::GetItemRectMin();
                    ImVec2 rmax = ImGui::GetItemRectMax();
                    ImDrawList* draw = ImGui::GetWindowDrawList();

                    if (is_today && !is_selected) {
                        draw->AddRect(rmin, rmax, IM_COL32(37, 99, 235, 220), 6.0f, 0, 1.8f);
                    }

                    if (has_tx) {
                        float cx = (rmin.x + rmax.x) * 0.5f;
                        float dy = rmax.y - 4.2f;
                        ImU32 inc_col = is_selected ? IM_COL32(134, 239, 172, 255) : IM_COL32(22, 163, 74, 255);
                        ImU32 exp_col = is_selected ? IM_COL32(254, 202, 202, 255) : IM_COL32(220, 38, 38, 255);
                        if (act.has_income && act.has_expense) {
                            draw->AddCircleFilled(ImVec2(cx - 3.6f, dy), 2.3f, inc_col);
                            draw->AddCircleFilled(ImVec2(cx + 3.6f, dy), 2.3f, exp_col);
                        } else {
                            draw->AddCircleFilled(ImVec2(cx, dy), 2.5f, act.has_income ? inc_col : exp_col);
                        }
                    }

                    if (has_tx && ImGui::IsItemHovered()) {
                        ImGui::BeginTooltip();
                        ImGui::Text("Ngày %s (%d giao dịch)",
                                    format_date_dmy(d, state->view_month, state->view_year).c_str(), act.tx_count);
                        if (act.has_income) {
                            ImGui::PushStyleColor(ImGuiCol_Text, kColIncome);
                            ImGui::Text("Thu: +%s", format_currency_vnd(act.income_total).c_str());
                            ImGui::PopStyleColor();
                        }
                        if (act.has_expense) {
                            ImGui::PushStyleColor(ImGuiCol_Text, kColExpense);
                            ImGui::Text("Chi: -%s", format_currency_vnd(act.expense_total).c_str());
                            ImGui::PopStyleColor();
                        }
                        ImGui::EndTooltip();
                    }
                }
            }
            ImGui::EndTable();
        }
        ImGui::PopStyleVar();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void render_form_section(AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    bool is_editing = (state->editing_id > 0);
    ImFont* title_f = (fonts != nullptr) ? fonts->title : nullptr;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
    if (ImGui::BeginChild("##form_panel", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
        if (is_editing) {
            char edit_title[64];
            std::snprintf(edit_title, sizeof(edit_title), "Chỉnh sửa giao dịch #%d", state->editing_id);
            draw_styled_text(title_f, kColWarning, edit_title);
        } else {
            draw_styled_text(title_f, kColText, "Thêm giao dịch mới");
        }
        ImGui::Separator();

        ImGui::TextUnformatted("Loại giao dịch *");
        ImGui::RadioButton("Chi tiêu", &state->form_type, TX_EXPENSE);
        ImGui::SameLine(0.0f, 24.0f);
        ImGui::RadioButton("Thu nhập", &state->form_type, TX_INCOME);

        float avail_w = ImGui::GetContentRegionAvail().x;
        float date_w = avail_w * 0.44f - 4.0f;
        float amount_w = avail_w - date_w - 8.0f;

        ImGui::BeginGroup();
        ImGui::TextUnformatted("Ngày (DD/MM/YYYY) *");
        ImGui::SetNextItemWidth(date_w);
        ImGui::InputTextWithHint("##form_date", "10/12/2026", state->form_date, sizeof(state->form_date));
        ImGui::EndGroup();

        ImGui::SameLine(0.0f, 8.0f);

        ImGui::BeginGroup();
        ImGui::TextUnformatted("Số tiền (VND) *");
        ImGui::SetNextItemWidth(amount_w);
        ImGui::InputTextWithHint(
            "##form_amount", "VD: 50000", state->form_amount, sizeof(state->form_amount),
            ImGuiInputTextFlags_CallbackCharFilter, filter_amount_chars_callback
        );
        ImGui::EndGroup();

        ImGui::TextUnformatted("Danh mục *");
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##form_category", get_category_name(state->form_category_index))) {
            int cat_count = get_category_count();
            for (int i = 0; i < cat_count; ++i) {
                bool sel = (state->form_category_index == i);
                if (ImGui::Selectable(get_category_name(i), sel)) {
                    state->form_category_index = i;
                }
                if (sel) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ImGui::TextUnformatted("Ghi chú *");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint("##form_note", "VD: Ăn trưa cơm tấm, đổ xăng, nhận lương...",
                                 state->form_note, sizeof(state->form_note));

        ImGui::TextUnformatted("Tên file ảnh hóa đơn (tùy chọn)");
        float pick_w = 88.0f;
        float img_w = ImGui::GetContentRegionAvail().x - pick_w - 6.0f;
        if (img_w < 100.0f) {
            img_w = 100.0f;
        }
        ImGui::SetNextItemWidth(img_w);
        ImGui::InputTextWithHint("##form_image", "VD: hoadon_01.jpg",
                                 state->form_image_file, sizeof(state->form_image_file));
        ImGui::SameLine(0.0f, 6.0f);

        if (styled_button("Chọn ảnh...", ImVec2(pick_w, 0.0f), kBtnNeutral)) {
            std::string picked_name;
            if (open_image_file_picker(&picked_name)) {
                copy_string_to_buffer(picked_name, state->form_image_file, sizeof(state->form_image_file));
            }
        }

        if (!state->error_message.empty()) {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, kColExpense);
            ImGui::TextWrapped("%s", state->error_message.c_str());
            ImGui::PopStyleColor();
        } else if (!state->status_message.empty()) {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, kColIncome);
            ImGui::TextWrapped("%s", state->status_message.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::Spacing();

        float btn_avail = ImGui::GetContentRegionAvail().x;
        float primary_w = btn_avail * 0.64f - 4.0f;
        float secondary_w = btn_avail - primary_w - 8.0f;

        if (styled_button(is_editing ? "Lưu thay đổi" : "Thêm giao dịch",
                          ImVec2(primary_w, 34.0f), is_editing ? kBtnSuccess : kBtnPrimary)) {
            handle_form_submit(state);
        }
        ImGui::SameLine(0.0f, 8.0f);

        if (styled_button(is_editing ? "Hủy sửa" : "Làm mới", ImVec2(secondary_w, 34.0f), kBtnNeutral)) {
            reset_form(state);
            if (is_editing) {
                set_app_feedback(state, false, "Đã hủy chế độ chỉnh sửa.");
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void render_table_section(AppState* state, const std::vector<Transaction>& visible_txs) {
    if (state == nullptr) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
    if (ImGui::BeginChild("##table_panel", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
        if (visible_txs.empty()) {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, kColMuted);
            ImGui::TextWrapped("%s", state->transactions.empty()
                ? "Chưa có giao dịch nào. Hãy chọn ngày trên lịch, nhập thông tin ở cột bên trái và bấm \"Thêm giao dịch\"."
                : "Không có giao dịch nào khớp với điều kiện tìm kiếm / bộ lọc hiện tại. Hãy thử đổi tháng hoặc bấm \"Đặt lại\".");
            ImGui::PopStyleColor();
        } else {
            ImGuiTableFlags flags =
                ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                ImGuiTableFlags_SizingStretchProp;

            if (ImGui::BeginTable("##transactions_table", 7, flags, ImVec2(0.0f, 0.0f))) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Ngày", ImGuiTableColumnFlags_WidthFixed, 92.0f);
                ImGui::TableSetupColumn("Loại", ImGuiTableColumnFlags_WidthFixed, 50.0f);
                ImGui::TableSetupColumn("Danh mục", ImGuiTableColumnFlags_WidthFixed, 94.0f);
                ImGui::TableSetupColumn("Số tiền", ImGuiTableColumnFlags_WidthFixed, 122.0f);
                ImGui::TableSetupColumn("Ghi chú", ImGuiTableColumnFlags_WidthStretch, 1.45f);
                ImGui::TableSetupColumn("Ảnh hóa đơn", ImGuiTableColumnFlags_WidthStretch, 0.85f);
                ImGui::TableSetupColumn("Hành động", ImGuiTableColumnFlags_WidthFixed, 114.0f);
                ImGui::TableHeadersRow();

                for (const Transaction& tx : visible_txs) {
                    ImGui::TableNextRow();
                    ImGui::PushID(tx.id);

                    if (state->editing_id == tx.id) {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, IM_COL32(254, 243, 199, 255));
                    }

                    bool is_inc = (tx.type == TX_INCOME);
                    const ImVec4& tx_col = is_inc ? kColIncome : kColExpense;

                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextUnformatted(tx.date.c_str());

                    ImGui::TableSetColumnIndex(1);
                    draw_styled_text(nullptr, tx_col, is_inc ? "Thu" : "Chi");

                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextUnformatted(tx.category.c_str());

                    ImGui::TableSetColumnIndex(3);
                    std::string money_str = (is_inc ? "+" : "-") + format_currency_vnd(tx.amount);
                    draw_styled_text(nullptr, tx_col, money_str.c_str());

                    ImGui::TableSetColumnIndex(4);
                    ImGui::TextWrapped("%s", tx.note.c_str());

                    ImGui::TableSetColumnIndex(5);
                    if (tx.image_file.empty()) {
                        draw_styled_text(nullptr, kColSubtle, "-");
                    } else {
                        draw_styled_text(nullptr, kColPrimary, tx.image_file.c_str());
                    }

                    ImGui::TableSetColumnIndex(6);
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 3.0f));
                    if (styled_button("Sửa", ImVec2(0.0f, 0.0f), kBtnSoftBlue)) {
                        begin_edit_transaction(state, tx.id);
                    }
                    ImGui::SameLine(0.0f, 6.0f);
                    if (styled_button("Xóa", ImVec2(0.0f, 0.0f), kBtnSoftRed)) {
                        state->pending_delete_id = tx.id;
                        state->open_delete_popup = true;
                    }
                    ImGui::PopStyleVar();
                    ImGui::PopID();
                }

                ImGui::EndTable();
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void render_main_window(AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    ImGuiWindowFlags window_flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    if (!ImGui::Begin("##ExpenseTrackerRoot", nullptr, window_flags)) {
        ImGui::End();
        return;
    }

    render_header_bar(state, fonts);
    ImGui::Spacing();
    render_summary_section(state, fonts);
    ImGui::Spacing();

    float avail_w = ImGui::GetContentRegionAvail().x;
    float avail_h = ImGui::GetContentRegionAvail().y;
    float col_gap = 12.0f;
    float left_w = 392.0f;
    if (left_w > avail_w * 0.40f) {
        left_w = avail_w * 0.40f;
    }
    if (left_w < 310.0f) {
        left_w = 310.0f;
    }
    float right_w = avail_w - left_w - col_gap;
    if (right_w < 340.0f) {
        right_w = 340.0f;
    }

    // Cot trai: Lich chon ngay + Form Them/Sua
    ImGui::BeginGroup();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    if (ImGui::BeginChild("##left_column", ImVec2(left_w, avail_h), ImGuiChildFlags_None)) {
        render_calendar_section(state, fonts);
        ImGui::Spacing();
        render_form_section(state, fonts);
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, col_gap);

    // Cot phai: Bo loc + Bang lich su + Thong ke danh muc
    FilterOptions filter_opts = build_filter_options_from_state(state);
    std::vector<Transaction> visible_txs = filter_transactions(state, &filter_opts);

    ImGui::BeginGroup();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    if (ImGui::BeginChild("##right_column", ImVec2(right_w, avail_h), ImGuiChildFlags_None)) {
        render_filter_section(state, visible_txs.size());
        ImGui::Spacing();

        float table_h = ImGui::GetContentRegionAvail().y - 162.0f - ImGui::GetStyle().ItemSpacing.y;
        if (table_h < 160.0f) {
            table_h = 160.0f;
        }
        if (ImGui::BeginChild("##table_wrapper", ImVec2(0.0f, table_h), ImGuiChildFlags_None)) {
            render_table_section(state, visible_txs);
        }
        ImGui::EndChild();

        ImGui::Spacing();
        render_category_stats_section(state, fonts);
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::EndGroup();

    render_delete_confirm_popup(state);
    ImGui::End();
}
