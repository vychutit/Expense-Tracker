#include "ui.h"

#include "storage.h"
#include "validation.h"

#include <cstdio>
#include <fstream>
#include <string>

namespace {

bool file_exists(const char* path) {
    std::ifstream ifs(path, std::ios::binary);
    return ifs.good();
}

// Callback loc ky tu truc tiep khi go vao o So tien: chi cho phep chu so va dau cham
int filter_amount_chars_callback(ImGuiInputTextCallbackData* data) {
    if (data == nullptr) {
        return 0;
    }
    ImWchar ch = data->EventChar;
    if ((ch >= '0' && ch <= '9') || ch == '.') {
        return 0; // Cho phep
    }
    return 1; // Chan chu cai, dau am, ky tu la
}

void draw_summary_card(
    const char* id,
    const char* label,
    const std::string& value_text,
    const char* subtitle,
    const ImVec4& bg_color,
    const ImVec4& border_color,
    const ImVec4& accent_color,
    float width,
    const UiFonts* fonts
) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, bg_color);
    ImGui::PushStyleColor(ImGuiCol_Border, border_color);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 14.0f));

    ImGuiWindowFlags card_flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    if (ImGui::BeginChild(id, ImVec2(width, 114.0f), ImGuiChildFlags_Borders, card_flags)) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.42f, 0.52f, 1.0f));
        ImGui::TextUnformatted(label);
        ImGui::PopStyleColor();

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
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.52f, 0.62f, 1.0f));
        ImGui::TextUnformatted(subtitle);
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();

    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

} // namespace

void setup_ui_style() {
    ImGui::StyleColorsLight();
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(18.0f, 16.0f);
    style.FramePadding = ImVec2(10.0f, 7.0f);
    style.ItemSpacing = ImVec2(10.0f, 9.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
    style.CellPadding = ImVec2(10.0f, 7.0f);

    style.WindowRounding = 0.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 6.0f;
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = ImVec4(0.11f, 0.15f, 0.23f, 1.0f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.47f, 0.53f, 0.62f, 1.0f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.95f, 0.96f, 0.98f, 1.0f);
    colors[ImGuiCol_ChildBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
    colors[ImGuiCol_PopupBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
    colors[ImGuiCol_Border] = ImVec4(0.84f, 0.88f, 0.93f, 1.0f);

    colors[ImGuiCol_FrameBg] = ImVec4(0.98f, 0.99f, 1.00f, 1.0f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.93f, 0.96f, 1.00f, 1.0f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.88f, 0.93f, 1.00f, 1.0f);

    colors[ImGuiCol_Button] = ImVec4(0.15f, 0.39f, 0.92f, 1.0f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.11f, 0.31f, 0.82f, 1.0f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.09f, 0.25f, 0.70f, 1.0f);

    colors[ImGuiCol_Header] = ImVec4(0.88f, 0.93f, 1.00f, 1.0f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.81f, 0.89f, 1.00f, 1.0f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.73f, 0.84f, 1.00f, 1.0f);

    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.93f, 0.95f, 0.98f, 1.0f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(0.82f, 0.86f, 0.92f, 1.0f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(0.90f, 0.92f, 0.96f, 1.0f);
    colors[ImGuiCol_TableRowBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(0.97f, 0.98f, 0.995f, 1.0f);

    colors[ImGuiCol_CheckMark] = ImVec4(0.15f, 0.39f, 0.92f, 1.0f);
    colors[ImGuiCol_Separator] = ImVec4(0.86f, 0.89f, 0.94f, 1.0f);
}

void load_vietnamese_fonts(UiFonts* fonts) {
    if (fonts == nullptr) {
        return;
    }

    fonts->regular = nullptr;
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
        fonts->regular = io.Fonts->AddFontFromFileTTF(chosen_regular, 18.0f, nullptr, vietnamese_ranges);
    } else {
        fonts->regular = io.Fonts->AddFontDefault();
    }

    const char* bold_source = (chosen_bold != nullptr) ? chosen_bold : chosen_regular;
    if (bold_source != nullptr) {
        fonts->bold = io.Fonts->AddFontFromFileTTF(bold_source, 26.0f, nullptr, vietnamese_ranges);
        fonts->title = io.Fonts->AddFontFromFileTTF(bold_source, 23.0f, nullptr, vietnamese_ranges);
    } else {
        fonts->bold = fonts->regular;
        fonts->title = fonts->regular;
    }

    if (fonts->regular != nullptr) {
        io.FontDefault = fonts->regular;
    }
}

void render_summary_section(const AppState* state, const UiFonts* fonts) {
    SummaryStats stats = calculate_overall_summary(state);

    float avail_width = ImGui::GetContentRegionAvail().x;
    float gap = 14.0f;
    float card_width = (avail_width - gap * 2.0f) / 3.0f;
    if (card_width < 180.0f) {
        card_width = 180.0f;
    }

    // The 1: Tong Thu (Xanh la)
    draw_summary_card(
        "##card_income",
        "TỔNG THU",
        format_currency_vnd(stats.total_income),
        "Tổng các khoản thu đã ghi nhận",
        ImVec4(0.93f, 0.99f, 0.95f, 1.0f),
        ImVec4(0.71f, 0.92f, 0.78f, 1.0f),
        ImVec4(0.08f, 0.56f, 0.25f, 1.0f),
        card_width,
        fonts
    );

    ImGui::SameLine(0.0f, gap);

    // The 2: Tong Chi (Do)
    draw_summary_card(
        "##card_expense",
        "TỔNG CHI",
        format_currency_vnd(stats.total_expense),
        "Tổng các khoản chi đã ghi nhận",
        ImVec4(1.00f, 0.94f, 0.94f, 1.0f),
        ImVec4(0.97f, 0.76f, 0.76f, 1.0f),
        ImVec4(0.84f, 0.16f, 0.16f, 1.0f),
        card_width,
        fonts
    );

    ImGui::SameLine(0.0f, gap);

    // The 3: So Du Hien Tai (Xanh duong neu >= 0, Vang cam neu < 0)
    bool is_negative_balance = (stats.balance < 0.0);
    ImVec4 bal_bg = is_negative_balance
        ? ImVec4(1.00f, 0.97f, 0.91f, 1.0f)
        : ImVec4(0.93f, 0.96f, 1.00f, 1.0f);
    ImVec4 bal_border = is_negative_balance
        ? ImVec4(0.96f, 0.83f, 0.56f, 1.0f)
        : ImVec4(0.73f, 0.84f, 0.98f, 1.0f);
    ImVec4 bal_accent = is_negative_balance
        ? ImVec4(0.82f, 0.45f, 0.03f, 1.0f)
        : ImVec4(0.14f, 0.37f, 0.88f, 1.0f);

    draw_summary_card(
        "##card_balance",
        "SỐ DƯ HIỆN TẠI",
        format_currency_vnd(stats.balance),
        "Tổng Thu - Tổng Chi",
        bal_bg,
        bal_border,
        bal_accent,
        card_width,
        fonts
    );
}

void render_form_section(AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 16.0f));
    if (ImGui::BeginChild("##form_panel", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PushFont(fonts->title);
        }
        ImGui::TextUnformatted("Thêm giao dịch mới");
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PopFont();
        }
        ImGui::Separator();
        ImGui::Spacing();

        // Loai giao dich: Chi / Thu
        ImGui::TextUnformatted("Loại giao dịch");
        ImGui::RadioButton("Chi tiêu", &state->form_type, TX_EXPENSE);
        ImGui::SameLine(0.0f, 24.0f);
        ImGui::RadioButton("Thu nhập", &state->form_type, TX_INCOME);

        ImGui::Spacing();

        // Ngay giao dich
        ImGui::TextUnformatted("Ngày (DD/MM/YYYY)");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint(
            "##form_date",
            "VD: 10/12/2026",
            state->form_date,
            sizeof(state->form_date)
        );

        ImGui::Spacing();

        // So tien (VND)
        ImGui::TextUnformatted("Số tiền (VND)");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint(
            "##form_amount",
            "VD: 50000",
            state->form_amount,
            sizeof(state->form_amount),
            ImGuiInputTextFlags_CallbackCharFilter,
            filter_amount_chars_callback
        );

        ImGui::Spacing();

        // Danh muc (ComboBox)
        ImGui::TextUnformatted("Danh mục");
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

        ImGui::Spacing();

        // Ghi chu
        ImGui::TextUnformatted("Ghi chú");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint(
            "##form_note",
            "VD: Ăn trưa, tiền xăng, lương tháng...",
            state->form_note,
            sizeof(state->form_note)
        );

        ImGui::Spacing();

        // Ten file anh hoa don (tuy chon)
        ImGui::TextUnformatted("Tên file ảnh hóa đơn (tùy chọn)");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint(
            "##form_image",
            "VD: hoadon_01.jpg",
            state->form_image_file,
            sizeof(state->form_image_file)
        );

        ImGui::Spacing();

        // Hien thi thong bao loi (do) hoac thanh cong (xanh la)
        if (!state->error_message.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.84f, 0.14f, 0.14f, 1.0f));
            ImGui::TextWrapped("%s", state->error_message.c_str());
            ImGui::PopStyleColor();
            ImGui::Spacing();
        } else if (!state->status_message.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.56f, 0.25f, 1.0f));
            ImGui::TextWrapped("%s", state->status_message.c_str());
            ImGui::PopStyleColor();
            ImGui::Spacing();
        }

        // Nut hanh dong
        float avail_w = ImGui::GetContentRegionAvail().x;
        float btn_gap = 10.0f;
        float submit_w = avail_w * 0.65f - btn_gap * 0.5f;
        float clear_w = avail_w - submit_w - btn_gap;

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        bool clicked_add = ImGui::Button("Thêm giao dịch", ImVec2(submit_w, 38.0f));
        ImGui::PopStyleColor();

        ImGui::SameLine(0.0f, btn_gap);

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.90f, 0.92f, 0.95f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.84f, 0.87f, 0.92f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.77f, 0.81f, 0.88f, 1.0f));
        bool clicked_reset = ImGui::Button("Làm mới", ImVec2(clear_w, 38.0f));
        ImGui::PopStyleColor(3);

        if (clicked_add) {
            double parsed_amount = 0.0;
            std::string validation_err;
            std::string trimmed_date = trim_string(state->form_date);
            std::string trimmed_note = trim_string(state->form_note);
            std::string trimmed_img = trim_string(state->form_image_file);

            if (validate_basic_transaction_input(trimmed_date, state->form_amount, &parsed_amount, &validation_err)) {
                TransactionType tx_type = (state->form_type == TX_INCOME) ? TX_INCOME : TX_EXPENSE;
                const char* cat_name = get_category_name(state->form_category_index);

                int new_id = add_transaction(
                    state,
                    trimmed_date,
                    tx_type,
                    cat_name,
                    parsed_amount,
                    trimmed_note,
                    trimmed_img
                );

                save_transactions_csv(state);
                reset_form(state);

                char msg[128];
                std::snprintf(msg, sizeof(msg), "Đã thêm giao dịch #%d thành công!", new_id);
                state->status_message = msg;
            } else {
                state->error_message = validation_err;
                state->status_message.clear();
            }
        }

        if (clicked_reset) {
            reset_form(state);
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void render_table_section(const AppState* state, const UiFonts* fonts) {
    if (state == nullptr) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 16.0f));
    if (ImGui::BeginChild("##table_panel", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders)) {
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PushFont(fonts->title);
        }
        ImGui::TextUnformatted("Lịch sử giao dịch");
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PopFont();
        }

        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.42f, 0.49f, 0.59f, 1.0f));
        ImGui::Text("(%zu giao dịch)", state->transactions.size());
        ImGui::PopStyleColor();

        ImGui::Separator();
        ImGui::Spacing();

        if (state->transactions.empty()) {
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.47f, 0.53f, 0.62f, 1.0f));
            ImGui::TextWrapped("Chưa có giao dịch nào. Hãy nhập thông tin ở cột bên trái và bấm \"Thêm giao dịch\" để bắt đầu.");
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
                ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 46.0f);
                ImGui::TableSetupColumn("Ngày", ImGuiTableColumnFlags_WidthFixed, 102.0f);
                ImGui::TableSetupColumn("Loại", ImGuiTableColumnFlags_WidthFixed, 68.0f);
                ImGui::TableSetupColumn("Danh mục", ImGuiTableColumnFlags_WidthFixed, 108.0f);
                ImGui::TableSetupColumn("Số tiền", ImGuiTableColumnFlags_WidthFixed, 130.0f);
                ImGui::TableSetupColumn("Ghi chú", ImGuiTableColumnFlags_WidthStretch, 1.4f);
                ImGui::TableSetupColumn("Ảnh hóa đơn", ImGuiTableColumnFlags_WidthStretch, 0.9f);
                ImGui::TableHeadersRow();

                // Hien thi giao dich moi nhat len tren cung
                for (int i = static_cast<int>(state->transactions.size()) - 1; i >= 0; --i) {
                    const Transaction& tx = state->transactions[static_cast<std::size_t>(i)];
                    ImGui::TableNextRow();

                    // Cot 0: ID
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("#%d", tx.id);

                    // Cot 1: Ngay
                    ImGui::TableSetColumnIndex(1);
                    ImGui::TextUnformatted(tx.date.c_str());

                    // Cot 2: Loai (phan mau Thu / Chi)
                    ImGui::TableSetColumnIndex(2);
                    if (tx.type == TX_INCOME) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.56f, 0.25f, 1.0f));
                        ImGui::TextUnformatted("Thu");
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.84f, 0.16f, 0.16f, 1.0f));
                        ImGui::TextUnformatted("Chi");
                        ImGui::PopStyleColor();
                    }

                    // Cot 3: Danh muc
                    ImGui::TableSetColumnIndex(3);
                    ImGui::TextUnformatted(tx.category.c_str());

                    // Cot 4: So tien (phan mau Thu / Chi)
                    ImGui::TableSetColumnIndex(4);
                    std::string money_str = (tx.type == TX_INCOME ? "+" : "-") + format_currency_vnd(tx.amount);
                    if (tx.type == TX_INCOME) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.56f, 0.25f, 1.0f));
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.84f, 0.16f, 0.16f, 1.0f));
                    }
                    ImGui::TextUnformatted(money_str.c_str());
                    ImGui::PopStyleColor();

                    // Cot 5: Ghi chu
                    ImGui::TableSetColumnIndex(5);
                    if (tx.note.empty()) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.60f, 0.65f, 0.72f, 1.0f));
                        ImGui::TextUnformatted("-");
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::TextWrapped("%s", tx.note.c_str());
                    }

                    // Cot 6: Ten file anh hoa don
                    ImGui::TableSetColumnIndex(6);
                    if (tx.image_file.empty()) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.60f, 0.65f, 0.72f, 1.0f));
                        ImGui::TextUnformatted("-");
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::TextUnformatted(tx.image_file.c_str());
                    }
                }

                ImGui::EndTable();
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void render_main_window(AppState* state, const UiFonts* fonts) {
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
        // Thanh tieu de ung dung
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PushFont(fonts->title);
        }
        ImGui::TextUnformatted("Quản Lý Thu Chi Cá Nhân — Expense Tracker");
        if (fonts != nullptr && fonts->title != nullptr) {
            ImGui::PopFont();
        }

        ImGui::SameLine();
        const char* badge = "Version 1.0 (MVP)";
        float badge_w = ImGui::CalcTextSize(badge).x;
        float right_edge_x = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - badge_w;
        if (right_edge_x > ImGui::GetCursorPosX()) {
            ImGui::SetCursorPosX(right_edge_x);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.15f, 0.39f, 0.92f, 1.0f));
        ImGui::TextUnformatted(badge);
        ImGui::PopStyleColor();

        ImGui::Spacing();

        // 1. Khu vuc The thong ke tong quan
        render_summary_section(state, fonts);

        ImGui::Spacing();
        ImGui::Spacing();

        // 2. Bo cuc 2 cot chinh: Cot trai (Form), Cot phai (Bang danh sach)
        float avail_w = ImGui::GetContentRegionAvail().x;
        float avail_h = ImGui::GetContentRegionAvail().y;
        float left_w = 370.0f;
        if (left_w > avail_w * 0.42f) {
            left_w = avail_w * 0.42f;
        }
        if (left_w < 280.0f) {
            left_w = 280.0f;
        }
        float col_gap = 14.0f;
        float right_w = avail_w - left_w - col_gap;
        if (right_w < 300.0f) {
            right_w = 300.0f;
        }

        ImGui::BeginGroup();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        if (ImGui::BeginChild("##left_column", ImVec2(left_w, avail_h), ImGuiChildFlags_None)) {
            render_form_section(state, fonts);
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::EndGroup();

        ImGui::SameLine(0.0f, col_gap);

        ImGui::BeginGroup();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        if (ImGui::BeginChild("##right_column", ImVec2(right_w, avail_h), ImGuiChildFlags_None)) {
            render_table_section(state, fonts);
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::EndGroup();
    }
    ImGui::End();
}
