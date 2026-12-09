#include "ui.h"

#include "storage.h"
#include "validation.h"

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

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

bool file_exists(const char* path) {
    std::ifstream ifs(path, std::ios::binary);
    return ifs.good();
}

// Callback chan truc tiep ky tu khong phai chu so / dau cham khi go vao o So tien
int filter_amount_chars_callback(ImGuiInputTextCallbackData* data) {
    if (data == nullptr) {
        return 0;
    }
    ImWchar ch = data->EventChar;
    if ((ch >= '0' && ch <= '9') || ch == '.') {
        return 0;
    }
    return 1;
}

// Mo hop thoai Windows chon file anh hoa don va tra ve ten file (UTF-8)
bool open_image_file_picker(std::string* out_filename) {
#ifdef _WIN32
    wchar_t file_buffer[MAX_PATH];
    file_buffer[0] = L'\0';

    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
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
    std::wstring base_name = (slash_pos == std::wstring::npos)
        ? full_path
        : full_path.substr(slash_pos + 1);

    int utf8_len = WideCharToMultiByte(
        CP_UTF8,
        0,
        base_name.c_str(),
        static_cast<int>(base_name.size()),
        nullptr,
        0,
        nullptr,
        nullptr
    );
    if (utf8_len <= 0) {
        return false;
    }

    std::string utf8_name(static_cast<std::size_t>(utf8_len), '\0');
    WideCharToMultiByte(
        CP_UTF8,
        0,
        base_name.c_str(),
        static_cast<int>(base_name.size()),
        &utf8_name[0],
        utf8_len,
        nullptr,
        nullptr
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
    int idx = find_category_index(category);
    switch (idx) {
        case 0: return ImVec4(0.95f, 0.45f, 0.17f, 1.0f); // An uong (Cam)
        case 1: return ImVec4(0.15f, 0.52f, 0.92f, 1.0f); // Di chuyen (Xanh duong)
        case 2: return ImVec4(0.49f, 0.30f, 0.90f, 1.0f); // Hoc tap (Tim)
        case 3: return ImVec4(0.89f, 0.24f, 0.48f, 1.0f); // Mua sam (Hong do)
        case 4: return ImVec4(0.09f, 0.64f, 0.32f, 1.0f); // Luong (Xanh la)
        default: return ImVec4(0.40f, 0.48f, 0.58f, 1.0f); // Khac (Xam xanh)
    }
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

    ImGuiWindowFlags card_flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    if (ImGui::BeginChild(id, ImVec2(width, 104.0f), ImGuiChildFlags_Borders, card_flags)) {
        if (fonts != nullptr && fonts->small_font != nullptr) {
            ImGui::PushFont(fonts->small_font);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.34f, 0.41f, 0.52f, 1.0f));
        ImGui::TextUnformatted(label);
        ImGui::PopStyleColor();
        if (fonts != nullptr && fonts->small_font != nullptr) {
            ImGui::PopFont();
        }

        ImGui::Spacing();

        if (fonts != nullptr && fonts->bold != nullptr) {
            ImGui::PushFont(fonts->bold);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, accent_color);
        ImGui::TextUnformatted(value_text.c_str());
        ImGui::PopStyleColor();
        if (fonts != nullptr && fonts->bold != nullptr) {
            ImGui::PopFont();
        }

        ImGui::Spacing();

        if (fonts != nullptr && fonts->small_font != nullptr) {
            ImGui::PushFont(fonts->small_font);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.52f, 0.62f, 1.0f));
        ImGui::TextUnformatted(subtitle.c_str());
        ImGui::PopStyleColor();
        if (fonts != nullptr && fonts->small_font != nullptr) {
            ImGui::PopFont();
        }
    }
    ImGui::EndChild();

    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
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

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = ImVec4(0.10f, 0.14f, 0.22f, 1.0f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.48f, 0.54f, 0.64f, 1.0f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.94f, 0.96f, 0.98f, 1.0f);
    colors[ImGuiCol_ChildBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
    colors[ImGuiCol_PopupBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
    colors[ImGuiCol_Border] = ImVec4(0.84f, 0.88f, 0.93f, 1.0f);

    colors[ImGuiCol_FrameBg] = ImVec4(0.98f, 0.99f, 1.00f, 1.0f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.92f, 0.96f, 1.00f, 1.0f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.86f, 0.92f, 1.00f, 1.0f);

    colors[ImGuiCol_Button] = ImVec4(0.15f, 0.39f, 0.92f, 1.0f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.11f, 0.31f, 0.82f, 1.0f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.08f, 0.25f, 0.70f, 1.0f);

    colors[ImGuiCol_Header] = ImVec4(0.88f, 0.93f, 1.00f, 1.0f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.80f, 0.88f, 1.00f, 1.0f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.71f, 0.83f, 1.00f, 1.0f);

    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.93f, 0.95f, 0.98f, 1.0f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.82f, 0.86f, 0.92f, 1.0f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.90f, 0.93f, 0.96f, 1.0f);
    colors[ImGuiCol_TableRowBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.97f, 0.98f, 0.995f, 1.0f);

    colors[ImGuiCol_CheckMark] = ImVec4(0.15f, 0.39f, 0.92f, 1.0f);
    colors[ImGuiCol_Separator] = ImVec4(0.87f, 0.90f, 0.94f, 1.0f);
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.08f, 0.12f, 0.20f, 0.45f);
}

void load_vietnamese_fonts(UiFonts* fonts) {
    if (fonts == nullptr) {
        return;
    }

    fonts->regular = nullptr;
    fonts->small_font = nullptr;
    fonts->bold = nullptr;
    fonts->title = nullptr;

    ImGuiIO& io = ImGui::GetIO();
    const ImWchar* vietnamese_ranges = io.Fonts->GetGlyphRangesVietnamese();

    const char* regular_candidates[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/tahoma.ttf"
    };
    const char* bold_candidates[] = {
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/tahomabd.ttf"
    };

    const char* chosen_regular = nullptr;
    for (std::size_t i = 0; i < sizeof(regular_candidates) / sizeof(regular_candidates[0]); ++i) {
        if (file_exists(regular_candidates[i])) {
            chosen_regular = regular_candidates[i];
            break;
        }
    }

    const char* chosen_bold = nullptr;
    for (std::size_t i = 0; i < sizeof(bold_candidates) / sizeof(bold_candidates[0]); ++i) {
        if (file_exists(bold_candidates[i])) {
            chosen_bold = bold_candidates[i];
            break;
        }
    }

    if (chosen_regular != nullptr) {
        fonts->regular = io.Fonts->AddFontFromFileTTF(chosen_regular, 17.0f, nullptr, vietnamese_ranges);
        fonts->small_font = io.Fonts->AddFontFromFileTTF(chosen_regular, 14.5f, nullptr, vietnamese_ranges);
    } else {
        fonts->regular = io.Fonts->AddFontDefault();
        fonts->small_font = fonts->regular;
    }

    const char* bold_source = (chosen_bold != nullptr) ? chosen_bold : chosen_regular;
    if (bold_source != nullptr) {
        fonts->bold = io.Fonts->AddFontFromFileTTF(bold_source, 23.0f, nullptr, vietnamese_ranges);
        fonts->title = io.Fonts->AddFontFromFileTTF(bold_source, 20.0f, nullptr, vietnamese_ranges);
    } else {
        fonts->bold = fonts->regular;
        fonts->title = fonts->regular;
    }

    if (fonts->regular != nullptr) {
        io.FontDefault = fonts->regular;
    }
}

void render_header_bar(AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    // Tieu de ben trai
    if (fonts != nullptr && fonts->title != nullptr) {
        ImGui::PushFont(fonts->title);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.09f, 0.14f, 0.24f, 1.0f));
    ImGui::TextUnformatted("Quản Lý Thu Chi Cá Nhân - Expense Tracker");
    ImGui::PopStyleColor();
    if (fonts != nullptr && fonts->title != nullptr) {
        ImGui::PopFont();
    }

    float title_end_x = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x;

    // Cum dieu khien Thang / Nam + Hom nay + Xuat bao cao ben phai
    const float controls_total_width = 516.0f;
    float right_start_x = ImGui::GetWindowWidth() - controls_total_width - 16.0f;
    if (right_start_x > title_end_x + 16.0f) {
        ImGui::SameLine(right_start_x);
    } else {
        ImGui::Spacing();
    }

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.90f, 0.93f, 0.97f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.82f, 0.87f, 0.95f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.74f, 0.81f, 0.92f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.12f, 0.18f, 0.28f, 1.0f));

    if (ImGui::Button("<##prev_month", ImVec2(28.0f, 0.0f))) {
        change_view_month(state, -1);
    }
    ImGui::SameLine(0.0f, 5.0f);

    // Chon Thang (1..12)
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

    if (ImGui::Button(">##next_month", ImVec2(28.0f, 0.0f))) {
        change_view_month(state, 1);
    }
    ImGui::SameLine(0.0f, 8.0f);

    // Chon Nam
    ImGui::SetNextItemWidth(96.0f);
    int year_val = state->view_year;
    if (ImGui::InputInt("##view_year_input", &year_val, 1, 1)) {
        if (year_val < 1900) {
            year_val = 1900;
        } else if (year_val > 2100) {
            year_val = 2100;
        }
        select_calendar_date(state, state->selected_day, state->view_month, year_val, state->editing_id < 0);
    }
    ImGui::SameLine(0.0f, 8.0f);

    if (ImGui::Button("Hôm nay", ImVec2(76.0f, 0.0f))) {
        jump_to_today(state);
    }

    ImGui::PopStyleColor(4);

    ImGui::SameLine(0.0f, 8.0f);

    // Nut Xuat bao cao .txt
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.06f, 0.56f, 0.36f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.05f, 0.46f, 0.29f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.04f, 0.38f, 0.24f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    if (ImGui::Button("Xuất báo cáo .txt", ImVec2(142.0f, 0.0f))) {
        char report_name[64];
        std::snprintf(report_name, sizeof(report_name), "bao_cao_%02d_%04d.txt", state->view_month, state->view_year);
        if (export_monthly_report_txt(state, state->view_month, state->view_year, report_name)) {
            state->status_message = std::string("Đã xuất báo cáo thành công: ") + report_name;
            state->error_message.clear();
        } else {
            state->error_message = std::string("Không thể ghi file báo cáo ") + report_name;
            state->status_message.clear();
        }
    }
    ImGui::PopStyleColor(4);
}

void render_summary_section(const AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    std::string selected_date = format_date_dmy(
        state->selected_day,
        state->selected_month,
        state->selected_year
    );
    SummaryStats stats = calculate_monthly_summary(
        state,
        state->view_month,
        state->view_year,
        selected_date
    );

    float avail_width = ImGui::GetContentRegionAvail().x;
    float gap = 12.0f;
    float card_width = (avail_width - gap * 3.0f) / 4.0f;
    if (card_width < 170.0f) {
        card_width = 170.0f;
    }

    char month_tag[32];
    std::snprintf(month_tag, sizeof(month_tag), "%02d/%04d", state->view_month, state->view_year);

    char inc_title[64];
    std::snprintf(inc_title, sizeof(inc_title), "TỔNG THU (THÁNG %s)", month_tag);
    char inc_sub[64];
    std::snprintf(inc_sub, sizeof(inc_sub), "%d khoản thu trong tháng", stats.income_count);

    // 1. Tong Thu Thang (Xanh la)
    draw_summary_card(
        "##card_income",
        inc_title,
        format_currency_vnd(stats.total_income),
        inc_sub,
        ImVec4(0.93f, 0.99f, 0.95f, 1.0f),
        ImVec4(0.68f, 0.91f, 0.76f, 1.0f),
        ImVec4(0.08f, 0.56f, 0.25f, 1.0f),
        card_width,
        fonts
    );

    ImGui::SameLine(0.0f, gap);

    char exp_title[64];
    std::snprintf(exp_title, sizeof(exp_title), "TỔNG CHI (THÁNG %s)", month_tag);
    char exp_sub[64];
    std::snprintf(exp_sub, sizeof(exp_sub), "%d khoản chi trong tháng", stats.expense_count);

    // 2. Tong Chi Thang (Do)
    draw_summary_card(
        "##card_expense",
        exp_title,
        format_currency_vnd(stats.total_expense),
        exp_sub,
        ImVec4(1.00f, 0.94f, 0.94f, 1.0f),
        ImVec4(0.97f, 0.75f, 0.75f, 1.0f),
        ImVec4(0.84f, 0.15f, 0.15f, 1.0f),
        card_width,
        fonts
    );

    ImGui::SameLine(0.0f, gap);

    // 3. So Du Thang (Xanh duong / Vang cam)
    bool neg_balance = (stats.balance < 0.0);
    ImVec4 bal_bg = neg_balance
        ? ImVec4(1.00f, 0.97f, 0.90f, 1.0f)
        : ImVec4(0.93f, 0.96f, 1.00f, 1.0f);
    ImVec4 bal_border = neg_balance
        ? ImVec4(0.96f, 0.82f, 0.52f, 1.0f)
        : ImVec4(0.71f, 0.83f, 0.98f, 1.0f);
    ImVec4 bal_accent = neg_balance
        ? ImVec4(0.82f, 0.45f, 0.02f, 1.0f)
        : ImVec4(0.14f, 0.37f, 0.88f, 1.0f);

    draw_summary_card(
        "##card_balance",
        "SỐ DƯ HIỆN TẠI (THÁNG)",
        format_currency_vnd(stats.balance),
        "Tổng Thu - Tổng Chi",
        bal_bg,
        bal_border,
        bal_accent,
        card_width,
        fonts
    );

    ImGui::SameLine(0.0f, gap);

    // 4. Tong Chi Ngay Dang Chon Tren Lich (Tim / Cam noi bat)
    char day_title[64];
    std::snprintf(day_title, sizeof(day_title), "CHI NGÀY %s", selected_date.c_str());
    char day_sub[64];
    std::snprintf(day_sub, sizeof(day_sub), "%d khoản chi trong ngày chọn", stats.selected_day_expense_count);

    draw_summary_card(
        "##card_selected_day",
        day_title,
        format_currency_vnd(stats.selected_day_expense),
        day_sub,
        ImVec4(0.96f, 0.94f, 1.00f, 1.0f),
        ImVec4(0.81f, 0.74f, 0.97f, 1.0f),
        ImVec4(0.47f, 0.22f, 0.84f, 1.0f),
        card_width,
        fonts
    );
}

void render_calendar_section(AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
    if (ImGui::BeginChild("##calendar_panel", ImVec2(0.0f, 258.0f), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar)) {
        // Tieu de lich + chu thich cham mau
        char cal_header[64];
        std::snprintf(cal_header, sizeof(cal_header), "Lịch Tháng %02d/%04d", state->view_month, state->view_year);
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PushFont(fonts->title);
        }
        ImGui::TextUnformatted(cal_header);
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PopFont();
        }

        ImGui::SameLine();
        if (fonts != nullptr && fonts->small_font != nullptr) {
            ImGui::PushFont(fonts->small_font);
        }
        float legend_w = 104.0f;
        float right_x = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - legend_w;
        if (right_x > ImGui::GetCursorPosX()) {
            ImGui::SetCursorPosX(right_x);
        }

        ImDrawList* header_draw = ImGui::GetWindowDrawList();
        ImVec2 pos_thu = ImGui::GetCursorScreenPos();
        float text_h = ImGui::GetTextLineHeight();
        header_draw->AddCircleFilled(
            ImVec2(pos_thu.x + 5.0f, pos_thu.y + text_h * 0.5f + 2.0f),
            4.0f,
            IM_COL32(22, 163, 74, 255)
        );
        ImGui::Dummy(ImVec2(11.0f, text_h));
        ImGui::SameLine(0.0f, 3.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.56f, 0.25f, 1.0f));
        ImGui::TextUnformatted("Thu");
        ImGui::PopStyleColor();

        ImGui::SameLine(0.0f, 12.0f);

        ImVec2 pos_chi = ImGui::GetCursorScreenPos();
        header_draw->AddCircleFilled(
            ImVec2(pos_chi.x + 5.0f, pos_chi.y + text_h * 0.5f + 2.0f),
            4.0f,
            IM_COL32(220, 38, 38, 255)
        );
        ImGui::Dummy(ImVec2(11.0f, text_h));
        ImGui::SameLine(0.0f, 3.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.84f, 0.15f, 0.15f, 1.0f));
        ImGui::TextUnformatted("Chi");
        ImGui::PopStyleColor();
        if (fonts != nullptr && fonts->small_font != nullptr) {
            ImGui::PopFont();
        }

        ImGui::Separator();

        // Tinh du lieu hoat dong theo tung ngay trong thang
        DayActivity day_acts[32];
        calculate_month_day_activities(state, state->view_month, state->view_year, day_acts);

        int today_d = 1;
        int today_m = 1;
        int today_y = 2026;
        get_today_dmy(&today_d, &today_m, &today_y);

        int total_days = days_in_month(state->view_month, state->view_year);
        int first_col = day_of_week_monday0(1, state->view_month, state->view_year);

        const char* weekdays[7] = {"T2", "T3", "T4", "T5", "T6", "T7", "CN"};

        ImGuiTableFlags cal_flags = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoBordersInBody;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(3.0f, 2.5f));
        if (ImGui::BeginTable("##calendar_grid", 7, cal_flags)) {
            // Hang tieu de thu trong tuan
            ImGui::TableNextRow();
            for (int c = 0; c < 7; ++c) {
                ImGui::TableSetColumnIndex(c);
                float col_w = ImGui::GetContentRegionAvail().x;
                float text_w = ImGui::CalcTextSize(weekdays[c]).x;
                if (col_w > text_w) {
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (col_w - text_w) * 0.5f);
                }
                if (c == 6) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.82f, 0.20f, 0.20f, 1.0f));
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.42f, 0.49f, 0.59f, 1.0f));
                }
                ImGui::TextUnformatted(weekdays[c]);
                ImGui::PopStyleColor();
            }

            // Ve luoi cac ngay trong thang (toi da 6 hang)
            int current_day = 1;
            for (int row = 0; row < 6 && current_day <= total_days; ++row) {
                ImGui::TableNextRow();
                for (int col = 0; col < 7; ++col) {
                    ImGui::TableSetColumnIndex(col);
                    int cell_index = row * 7 + col;
                    if (cell_index < first_col || current_day > total_days) {
                        ImGui::Dummy(ImVec2(0.0f, 28.0f));
                        continue;
                    }

                    int d = current_day;
                    ++current_day;

                    bool is_selected =
                        (d == state->selected_day &&
                         state->view_month == state->selected_month &&
                         state->view_year == state->selected_year);
                    bool is_today =
                        (d == today_d && state->view_month == today_m && state->view_year == today_y);
                    const DayActivity& act = day_acts[d];
                    bool has_tx = (act.tx_count > 0);

                    ImVec4 btn_bg = ImVec4(0.97f, 0.98f, 0.995f, 1.0f);
                    ImVec4 btn_hover = ImVec4(0.89f, 0.93f, 1.00f, 1.0f);
                    ImVec4 btn_active = ImVec4(0.80f, 0.87f, 1.00f, 1.0f);
                    ImVec4 txt_col = (col == 6)
                        ? ImVec4(0.76f, 0.18f, 0.18f, 1.0f)
                        : ImVec4(0.14f, 0.19f, 0.28f, 1.0f);

                    if (is_selected) {
                        btn_bg = ImVec4(0.15f, 0.39f, 0.92f, 1.0f);
                        btn_hover = ImVec4(0.11f, 0.32f, 0.82f, 1.0f);
                        btn_active = ImVec4(0.09f, 0.26f, 0.72f, 1.0f);
                        txt_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
                    } else if (has_tx) {
                        if (act.has_expense && act.has_income) {
                            btn_bg = ImVec4(0.93f, 0.94f, 1.00f, 1.0f);
                        } else if (act.has_income) {
                            btn_bg = ImVec4(0.90f, 0.98f, 0.93f, 1.0f);
                        } else {
                            btn_bg = ImVec4(1.00f, 0.93f, 0.93f, 1.0f);
                        }
                    }

                    ImGui::PushStyleColor(ImGuiCol_Button, btn_bg);
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, btn_hover);
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, btn_active);
                    ImGui::PushStyleColor(ImGuiCol_Text, txt_col);

                    char day_btn_label[24];
                    std::snprintf(day_btn_label, sizeof(day_btn_label), "%d##cal_d_%d", d, d);
                    if (ImGui::Button(day_btn_label, ImVec2(-1.0f, 28.0f))) {
                        select_calendar_date(state, d, state->view_month, state->view_year, true);
                    }

                    ImGui::PopStyleColor(4);

                    ImVec2 rect_min = ImGui::GetItemRectMin();
                    ImVec2 rect_max = ImGui::GetItemRectMax();
                    ImDrawList* draw_list = ImGui::GetWindowDrawList();

                    // Vien danh dau Hom nay neu khong dang chon
                    if (is_today && !is_selected) {
                        draw_list->AddRect(
                            rect_min,
                            rect_max,
                            IM_COL32(37, 99, 235, 220),
                            6.0f,
                            0,
                            1.8f
                        );
                    }

                    // Ve cham mau danh dau ngay co phat sinh giao dich Thu / Chi
                    if (has_tx) {
                        float center_x = (rect_min.x + rect_max.x) * 0.5f;
                        float dot_y = rect_max.y - 4.2f;
                        ImU32 inc_col = is_selected ? IM_COL32(134, 239, 172, 255) : IM_COL32(22, 163, 74, 255);
                        ImU32 exp_col = is_selected ? IM_COL32(254, 202, 202, 255) : IM_COL32(220, 38, 38, 255);

                        if (act.has_income && act.has_expense) {
                            draw_list->AddCircleFilled(ImVec2(center_x - 3.6f, dot_y), 2.3f, inc_col);
                            draw_list->AddCircleFilled(ImVec2(center_x + 3.6f, dot_y), 2.3f, exp_col);
                        } else if (act.has_income) {
                            draw_list->AddCircleFilled(ImVec2(center_x, dot_y), 2.5f, inc_col);
                        } else {
                            draw_list->AddCircleFilled(ImVec2(center_x, dot_y), 2.5f, exp_col);
                        }
                    }

                    // Tooltip chi tiet khi re chuot len ngay co giao dich
                    if (has_tx && ImGui::IsItemHovered()) {
                        ImGui::BeginTooltip();
                        ImGui::Text("Ngày %s (%d giao dịch)",
                                    format_date_dmy(d, state->view_month, state->view_year).c_str(),
                                    act.tx_count);
                        if (act.has_income) {
                            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.56f, 0.25f, 1.0f));
                            ImGui::Text("Thu: +%s", format_currency_vnd(act.income_total).c_str());
                            ImGui::PopStyleColor();
                        }
                        if (act.has_expense) {
                            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.84f, 0.15f, 0.15f, 1.0f));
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

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 12.0f));
    if (ImGui::BeginChild("##form_panel", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PushFont(fonts->title);
        }
        if (is_editing) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.80f, 0.43f, 0.02f, 1.0f));
            ImGui::Text("Chỉnh sửa giao dịch #%d", state->editing_id);
            ImGui::PopStyleColor();
        } else {
            ImGui::TextUnformatted("Thêm giao dịch mới");
        }
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PopFont();
        }
        ImGui::Separator();

        // Loai giao dich
        ImGui::TextUnformatted("Loại giao dịch *");
        ImGui::RadioButton("Chi tiêu", &state->form_type, TX_EXPENSE);
        ImGui::SameLine(0.0f, 24.0f);
        ImGui::RadioButton("Thu nhập", &state->form_type, TX_INCOME);

        // Ngay + So tien dat cung 1 dong 2 cot cho gon dep
        float avail_w = ImGui::GetContentRegionAvail().x;
        float half_gap = 8.0f;
        float date_w = avail_w * 0.44f - half_gap * 0.5f;
        float amount_w = avail_w - date_w - half_gap;

        ImGui::BeginGroup();
        ImGui::TextUnformatted("Ngày (DD/MM/YYYY) *");
        ImGui::SetNextItemWidth(date_w);
        ImGui::InputTextWithHint(
            "##form_date",
            "10/12/2026",
            state->form_date,
            sizeof(state->form_date)
        );
        ImGui::EndGroup();

        ImGui::SameLine(0.0f, half_gap);

        ImGui::BeginGroup();
        ImGui::TextUnformatted("Số tiền (VND) *");
        ImGui::SetNextItemWidth(amount_w);
        ImGui::InputTextWithHint(
            "##form_amount",
            "VD: 50000",
            state->form_amount,
            sizeof(state->form_amount),
            ImGuiInputTextFlags_CallbackCharFilter,
            filter_amount_chars_callback
        );
        ImGui::EndGroup();

        // Danh muc
        ImGui::TextUnformatted("Danh mục *");
        ImGui::SetNextItemWidth(-1.0f);
        const char* current_cat = get_category_name(state->form_category_index);
        if (ImGui::BeginCombo("##form_category", current_cat)) {
            int cat_count = get_category_count();
            for (int i = 0; i < cat_count; ++i) {
                bool is_selected = (state->form_category_index == i);
                if (ImGui::Selectable(get_category_name(i), is_selected)) {
                    state->form_category_index = i;
                }
                if (is_selected) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        // Ghi chu
        ImGui::TextUnformatted("Ghi chú *");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint(
            "##form_note",
            "VD: Ăn trưa cơm tấm, đổ xăng, nhận lương...",
            state->form_note,
            sizeof(state->form_note)
        );

        // Ten file anh hoa don (tuy chon) + nut chon file anh
        ImGui::TextUnformatted("Tên file ảnh hóa đơn (tùy chọn)");
        float pick_btn_w = 88.0f;
        float img_input_w = ImGui::GetContentRegionAvail().x - pick_btn_w - 6.0f;
        if (img_input_w < 100.0f) {
            img_input_w = 100.0f;
        }
        ImGui::SetNextItemWidth(img_input_w);
        ImGui::InputTextWithHint(
            "##form_image",
            "VD: hoadon_01.jpg",
            state->form_image_file,
            sizeof(state->form_image_file)
        );
        ImGui::SameLine(0.0f, 6.0f);

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.90f, 0.93f, 0.97f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.82f, 0.87f, 0.95f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.74f, 0.81f, 0.92f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.14f, 0.20f, 0.30f, 1.0f));
        if (ImGui::Button("Chọn ảnh...", ImVec2(pick_btn_w, 0.0f))) {
            std::string picked_name;
            if (open_image_file_picker(&picked_name)) {
                copy_string_to_buffer(picked_name, state->form_image_file, sizeof(state->form_image_file));
            }
        }
        ImGui::PopStyleColor(4);

        // Thong bao loi (do) hoac trang thai (xanh la)
        if (!state->error_message.empty()) {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.84f, 0.14f, 0.14f, 1.0f));
            ImGui::TextWrapped("%s", state->error_message.c_str());
            ImGui::PopStyleColor();
        } else if (!state->status_message.empty()) {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.07f, 0.55f, 0.25f, 1.0f));
            ImGui::TextWrapped("%s", state->status_message.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::Spacing();

        // Nut gui form & lam moi / huy sua
        float btn_avail = ImGui::GetContentRegionAvail().x;
        float btn_gap = 8.0f;
        float primary_w = btn_avail * 0.64f - btn_gap * 0.5f;
        float secondary_w = btn_avail - primary_w - btn_gap;

        if (is_editing) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.08f, 0.56f, 0.27f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.06f, 0.46f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.05f, 0.38f, 0.18f, 1.0f));
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.39f, 0.92f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.11f, 0.31f, 0.82f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.08f, 0.25f, 0.70f, 1.0f));
        }
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        bool clicked_submit = ImGui::Button(
            is_editing ? "Lưu thay đổi" : "Thêm giao dịch",
            ImVec2(primary_w, 34.0f)
        );
        ImGui::PopStyleColor(4);

        ImGui::SameLine(0.0f, btn_gap);

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.90f, 0.92f, 0.95f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.83f, 0.87f, 0.92f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.76f, 0.81f, 0.88f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.15f, 0.20f, 0.30f, 1.0f));
        bool clicked_secondary = ImGui::Button(
            is_editing ? "Hủy sửa" : "Làm mới",
            ImVec2(secondary_w, 34.0f)
        );
        ImGui::PopStyleColor(4);

        if (clicked_submit) {
            double parsed_amount = 0.0;
            std::string err_msg;
            std::string trimmed_date = trim_string(state->form_date);
            std::string cat_name = get_category_name(state->form_category_index);
            std::string trimmed_note = trim_string(state->form_note);
            std::string trimmed_img = trim_string(state->form_image_file);

            if (validate_transaction_input(
                    trimmed_date,
                    state->form_amount,
                    cat_name,
                    trimmed_note,
                    &parsed_amount,
                    &err_msg
                )) {
                TransactionType tx_type = (state->form_type == TX_INCOME) ? TX_INCOME : TX_EXPENSE;

                int d = 1;
                int m = 1;
                int y = 2026;
                parse_date_dmy(trimmed_date, &d, &m, &y);

                if (is_editing) {
                    int target_id = state->editing_id;
                    if (update_transaction(
                            state,
                            target_id,
                            trimmed_date,
                            tx_type,
                            cat_name,
                            parsed_amount,
                            trimmed_note,
                            trimmed_img
                        )) {
                        bool saved = save_transactions_csv(state);
                        select_calendar_date(state, d, m, y, false);
                        reset_form(state);
                        if (saved) {
                            state->status_message = "Đã cập nhật giao dịch #" + std::to_string(target_id) + " và lưu CSV.";
                        } else {
                            state->error_message = "Đã cập nhật trên bộ nhớ nhưng không thể lưu monny_data.csv.";
                        }
                    } else {
                        state->error_message = "Không tìm thấy giao dịch cần sửa.";
                        state->status_message.clear();
                    }
                } else {
                    int new_id = add_transaction(
                        state,
                        trimmed_date,
                        tx_type,
                        cat_name,
                        parsed_amount,
                        trimmed_note,
                        trimmed_img
                    );
                    bool saved = save_transactions_csv(state);
                    select_calendar_date(state, d, m, y, false);
                    reset_form(state);
                    if (saved) {
                        state->status_message = "Đã thêm giao dịch #" + std::to_string(new_id) + " và tự động lưu CSV.";
                    } else {
                        state->error_message = "Đã thêm giao dịch nhưng lỗi khi lưu monny_data.csv.";
                    }
                }
            } else {
                state->error_message = err_msg;
                state->status_message.clear();
            }
        }

        if (clicked_secondary) {
            if (is_editing) {
                cancel_edit_transaction(state);
                state->status_message = "Đã hủy chế độ chỉnh sửa.";
            } else {
                reset_form(state);
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void render_filter_section(AppState* state, std::size_t shown_count) {
    if (state == nullptr) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
    if (ImGui::BeginChild("##filter_panel", ImVec2(0.0f, 84.0f), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar)) {
        float avail_w = ImGui::GetContentRegionAvail().x;
        float reset_w = 88.0f;
        float type_w = 128.0f;
        float cat_w = 152.0f;
        float gaps = 8.0f * 3.0f;
        float search_w = avail_w - reset_w - type_w - cat_w - gaps;
        if (search_w < 130.0f) {
            search_w = 130.0f;
        }

        // Hang 1: O tim kiem + Bo loc Loai + Bo loc Danh muc + Nut Dat lai
        ImGui::SetNextItemWidth(search_w);
        ImGui::InputTextWithHint(
            "##search_input",
            "Tìm kiếm theo ghi chú, danh mục hoặc tên ảnh...",
            state->search_query,
            sizeof(state->search_query)
        );

        ImGui::SameLine(0.0f, 8.0f);

        const char* type_labels[3] = {"Loại: Tất cả", "Chỉ Thu", "Chỉ Chi"};
        ImGui::SetNextItemWidth(type_w);
        if (ImGui::BeginCombo("##filter_type", type_labels[state->filter_type])) {
            for (int i = 0; i < 3; ++i) {
                bool sel = (state->filter_type == i);
                if (ImGui::Selectable(type_labels[i], sel)) {
                    state->filter_type = i;
                }
                if (sel) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine(0.0f, 8.0f);

        std::string cat_preview = (state->filter_category_index == 0)
            ? "Danh mục: Tất cả"
            : std::string(get_category_name(state->filter_category_index - 1));
        ImGui::SetNextItemWidth(cat_w);
        if (ImGui::BeginCombo("##filter_category", cat_preview.c_str())) {
            bool all_sel = (state->filter_category_index == 0);
            if (ImGui::Selectable("Tất cả danh mục", all_sel)) {
                state->filter_category_index = 0;
            }
            if (all_sel) {
                ImGui::SetItemDefaultFocus();
            }

            int cat_count = get_category_count();
            for (int i = 0; i < cat_count; ++i) {
                bool sel = (state->filter_category_index == i + 1);
                if (ImGui::Selectable(get_category_name(i), sel)) {
                    state->filter_category_index = i + 1;
                }
                if (sel) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ImGui::SameLine(0.0f, 8.0f);

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.90f, 0.92f, 0.96f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.83f, 0.87f, 0.93f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.76f, 0.81f, 0.89f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.15f, 0.20f, 0.30f, 1.0f));
        if (ImGui::Button("Đặt lại", ImVec2(reset_w, 0.0f))) {
            reset_filters(state);
        }
        ImGui::PopStyleColor(4);

        // Hang 2: Checkbox loc theo ngay dang chon / thang dang chon + so luong ket qua
        std::string sel_date = format_date_dmy(
            state->selected_day,
            state->selected_month,
            state->selected_year
        );
        char day_chk_label[96];
        std::snprintf(day_chk_label, sizeof(day_chk_label), "Chỉ xem ngày đang chọn trên lịch (%s)", sel_date.c_str());
        ImGui::Checkbox(day_chk_label, &state->filter_only_selected_day);

        ImGui::SameLine(0.0f, 18.0f);

        ImGui::BeginDisabled(state->filter_only_selected_day);
        char month_chk_label[64];
        std::snprintf(month_chk_label, sizeof(month_chk_label), "Trong tháng %02d/%04d", state->view_month, state->view_year);
        ImGui::Checkbox(month_chk_label, &state->filter_only_selected_month);
        ImGui::EndDisabled();

        char count_text[64];
        std::snprintf(count_text, sizeof(count_text), "Hiển thị %zu / %zu giao dịch", shown_count, state->transactions.size());
        float count_w = ImGui::CalcTextSize(count_text).x;
        float right_x = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - count_w;
        if (right_x > ImGui::GetCursorPosX() + 10.0f) {
            ImGui::SameLine();
            ImGui::SetCursorPosX(right_x);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.40f, 0.47f, 0.57f, 1.0f));
            ImGui::TextUnformatted(count_text);
            ImGui::PopStyleColor();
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
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.46f, 0.53f, 0.62f, 1.0f));
            if (state->transactions.empty()) {
                ImGui::TextWrapped("Chưa có giao dịch nào. Hãy chọn ngày trên lịch, nhập thông tin ở cột bên trái và bấm \"Thêm giao dịch\".");
            } else {
                ImGui::TextWrapped("Không có giao dịch nào khớp với điều kiện tìm kiếm / bộ lọc hiện tại. Hãy thử đổi tháng hoặc bấm \"Đặt lại\".");
            }
            ImGui::PopStyleColor();
        } else {
            ImGuiTableFlags table_flags =
                ImGuiTableFlags_Borders |
                ImGuiTableFlags_RowBg |
                ImGuiTableFlags_Resizable |
                ImGuiTableFlags_ScrollY |
                ImGuiTableFlags_SizingStretchProp;

            if (ImGui::BeginTable("##transactions_table", 7, table_flags, ImVec2(0.0f, 0.0f))) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Ngày", ImGuiTableColumnFlags_WidthFixed, 92.0f);
                ImGui::TableSetupColumn("Loại", ImGuiTableColumnFlags_WidthFixed, 50.0f);
                ImGui::TableSetupColumn("Danh mục", ImGuiTableColumnFlags_WidthFixed, 94.0f);
                ImGui::TableSetupColumn("Số tiền", ImGuiTableColumnFlags_WidthFixed, 122.0f);
                ImGui::TableSetupColumn("Ghi chú", ImGuiTableColumnFlags_WidthStretch, 1.45f);
                ImGui::TableSetupColumn("Ảnh hóa đơn", ImGuiTableColumnFlags_WidthStretch, 0.85f);
                ImGui::TableSetupColumn("Hành động", ImGuiTableColumnFlags_WidthFixed, 114.0f);
                ImGui::TableHeadersRow();

                for (std::size_t i = 0; i < visible_txs.size(); ++i) {
                    const Transaction& tx = visible_txs[i];
                    ImGui::TableNextRow();
                    ImGui::PushID(tx.id);

                    // To sang hang dang duoc chon Sua
                    if (state->editing_id == tx.id) {
                        ImGui::TableSetBgColor(
                            ImGuiTableBgTarget_RowBg0,
                            IM_COL32(254, 243, 199, 255)
                        );
                    }

                    // 0. Ngay
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextUnformatted(tx.date.c_str());

                    // 1. Loai
                    ImGui::TableSetColumnIndex(1);
                    if (tx.type == TX_INCOME) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.56f, 0.25f, 1.0f));
                        ImGui::TextUnformatted("Thu");
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.84f, 0.15f, 0.15f, 1.0f));
                        ImGui::TextUnformatted("Chi");
                        ImGui::PopStyleColor();
                    }

                    // 2. Danh muc
                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextUnformatted(tx.category.c_str());

                    // 3. So tien
                    ImGui::TableSetColumnIndex(3);
                    std::string money_str = (tx.type == TX_INCOME ? "+" : "-") + format_currency_vnd(tx.amount);
                    if (tx.type == TX_INCOME) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.56f, 0.25f, 1.0f));
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.84f, 0.15f, 0.15f, 1.0f));
                    }
                    ImGui::TextUnformatted(money_str.c_str());
                    ImGui::PopStyleColor();

                    // 4. Ghi chu
                    ImGui::TableSetColumnIndex(4);
                    ImGui::TextWrapped("%s", tx.note.c_str());

                    // 5. Ten file anh hoa don
                    ImGui::TableSetColumnIndex(5);
                    if (tx.image_file.empty()) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.62f, 0.67f, 0.74f, 1.0f));
                        ImGui::TextUnformatted("-");
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.15f, 0.39f, 0.85f, 1.0f));
                        ImGui::TextUnformatted(tx.image_file.c_str());
                        ImGui::PopStyleColor();
                    }

                    // 6. Hanh dong: Sua / Xoa
                    ImGui::TableSetColumnIndex(6);
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 3.0f));

                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.88f, 0.93f, 1.00f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.77f, 0.86f, 1.00f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.66f, 0.79f, 1.00f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.10f, 0.31f, 0.76f, 1.0f));
                    if (ImGui::Button("Sửa")) {
                        begin_edit_transaction(state, tx.id);
                    }
                    ImGui::PopStyleColor(4);

                    ImGui::SameLine(0.0f, 6.0f);

                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.00f, 0.90f, 0.90f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.98f, 0.78f, 0.78f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.94f, 0.65f, 0.65f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.80f, 0.13f, 0.13f, 1.0f));
                    if (ImGui::Button("Xóa")) {
                        state->pending_delete_id = tx.id;
                        state->open_delete_popup = true;
                    }
                    ImGui::PopStyleColor(4);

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

void render_category_stats_section(const AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    std::vector<CategoryStat> stats = calculate_monthly_category_expenses(
        state,
        state->view_month,
        state->view_year
    );

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
    if (ImGui::BeginChild("##category_stats_panel", ImVec2(0.0f, 162.0f), ImGuiChildFlags_Borders)) {
        char title_buf[80];
        std::snprintf(
            title_buf,
            sizeof(title_buf),
            "Thống kê chi tiêu theo danh mục - Tháng %02d/%04d",
            state->view_month,
            state->view_year
        );

        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PushFont(fonts->title);
        }
        ImGui::TextUnformatted(title_buf);
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PopFont();
        }
        ImGui::Separator();

        bool any_expense = false;
        for (std::size_t i = 0; i < stats.size(); ++i) {
            if (stats[i].tx_count > 0) {
                any_expense = true;
                break;
            }
        }

        if (!any_expense) {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.47f, 0.53f, 0.62f, 1.0f));
            ImGui::TextUnformatted("Chưa có khoản chi tiêu nào trong tháng này để thống kê theo danh mục.");
            ImGui::PopStyleColor();
        } else {
            ImGuiTableFlags stat_flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoBordersInBody;
            if (ImGui::BeginTable("##cat_breakdown_table", 4, stat_flags)) {
                ImGui::TableSetupColumn("Danh mục", ImGuiTableColumnFlags_WidthFixed, 108.0f);
                ImGui::TableSetupColumn("Biểu đồ", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                ImGui::TableSetupColumn("Số tiền", ImGuiTableColumnFlags_WidthFixed, 128.0f);
                ImGui::TableSetupColumn("Tỷ lệ", ImGuiTableColumnFlags_WidthFixed, 66.0f);

                for (std::size_t i = 0; i < stats.size(); ++i) {
                    const CategoryStat& cs = stats[i];
                    if (cs.tx_count == 0) {
                        continue;
                    }

                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%s (%d)", cs.category.c_str(), cs.tx_count);

                    ImGui::TableSetColumnIndex(1);
                    ImVec4 bar_color = get_category_bar_color(cs.category);
                    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, bar_color);
                    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.92f, 0.94f, 0.97f, 1.0f));
                    float fraction = static_cast<float>(cs.percentage / 100.0);
                    ImGui::ProgressBar(fraction, ImVec2(-1.0f, 16.0f), "");
                    ImGui::PopStyleColor(2);

                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextUnformatted(format_currency_vnd(cs.total_amount).c_str());

                    ImGui::TableSetColumnIndex(3);
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.42f, 0.52f, 1.0f));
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
    if (state == nullptr) {
        return;
    }

    const char* popup_title = "Xác nhận xóa giao dịch";
    if (state->open_delete_popup) {
        ImGui::OpenPopup(popup_title);
        state->open_delete_popup = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(430.0f, 0.0f), ImGuiCond_Appearing);

    if (ImGui::BeginPopupModal(popup_title, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const Transaction* tx = find_transaction_by_id(state, state->pending_delete_id);
        if (tx == nullptr) {
            ImGui::TextUnformatted("Giao dịch không còn tồn tại.");
            ImGui::Spacing();
            if (ImGui::Button("Đóng", ImVec2(100.0f, 0.0f))) {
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

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.84f, 0.15f, 0.15f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.72f, 0.11f, 0.11f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.60f, 0.09f, 0.09f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            if (ImGui::Button("Xác nhận xóa", ImVec2(140.0f, 34.0f))) {
                int del_id = state->pending_delete_id;
                if (delete_transaction_by_id(state, del_id)) {
                    bool saved = save_transactions_csv(state);
                    if (saved) {
                        state->status_message = "Đã xóa giao dịch #" + std::to_string(del_id) + " và cập nhật CSV.";
                        state->error_message.clear();
                    } else {
                        state->error_message = "Đã xóa nhưng không thể ghi lại monny_data.csv.";
                    }
                }
                state->pending_delete_id = -1;
                ImGui::CloseCurrentPopup();
            }
            ImGui::PopStyleColor(4);

            ImGui::SameLine(0.0f, 12.0f);

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.90f, 0.92f, 0.95f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.83f, 0.87f, 0.92f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.76f, 0.81f, 0.88f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.14f, 0.20f, 0.30f, 1.0f));
            if (ImGui::Button("Hủy bỏ", ImVec2(110.0f, 34.0f))) {
                state->pending_delete_id = -1;
                ImGui::CloseCurrentPopup();
            }
            ImGui::PopStyleColor(4);
        }

        ImGui::EndPopup();
    }
}

void render_main_window(AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    ImGuiWindowFlags window_flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoNavFocus;

    if (ImGui::Begin("##ExpenseTrackerRoot", nullptr, window_flags)) {
        // 1. Thanh tieu de + Bo chon Thang/Nam + Xuat bao cao
        render_header_bar(state, fonts);
        ImGui::Spacing();

        // 2. 4 The thong ke tu dong (Thu thang, Chi thang, So du thang, Chi ngay dang chon)
        render_summary_section(state, fonts);
        ImGui::Spacing();

        // 3. Bo cuc 2 cot chinh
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

        // Cot phai: Thanh Tim kiem & Loc + Bang giao dich + Thong ke danh muc
        FilterOptions filter_opts = build_filter_options_from_state(state);
        std::vector<Transaction> visible_txs = filter_transactions(state, &filter_opts);

        ImGui::BeginGroup();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        if (ImGui::BeginChild("##right_column", ImVec2(right_w, avail_h), ImGuiChildFlags_None)) {
            render_filter_section(state, visible_txs.size());
            ImGui::Spacing();

            float stats_panel_h = 162.0f;
            float spacing_h = ImGui::GetStyle().ItemSpacing.y;
            float table_h = ImGui::GetContentRegionAvail().y - stats_panel_h - spacing_h;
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

        // Popup xac nhan xoa giao dich
        render_delete_confirm_popup(state);
    }
    ImGui::End();
}
