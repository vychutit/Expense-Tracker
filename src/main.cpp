#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <GLFW/glfw3.h>

#include "logo_data.h"
#include "storage.h"
#include "transaction.h"
#include "ui.h"

#include <cstdint>
#include <cstdio>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

static void glfw_error_callback(int error, const char* description) {
    std::fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

static GLuint create_embedded_logo_texture() {
    GLuint tex_id = 0;
    glGenTextures(1, &tex_id);
    glBindTexture(GL_TEXTURE_2D, tex_id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        kMonnyLogoWidth,
        kMonnyLogoHeight,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        kMonnyLogoRgba
    );
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex_id;
}

int main() {
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) {
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        1340, 820, "MONNY - Quản lý thu chi cá nhân", nullptr, nullptr
    );
    if (window == nullptr) {
        glfwTerminate();
        return 1;
    }

    // Gan icon logo MONNY cho thanh tieu de & taskbar
    GLFWimage window_icon = {};
    window_icon.width = kMonnyLogoWidth;
    window_icon.height = kMonnyLogoHeight;
    window_icon.pixels = const_cast<unsigned char*>(kMonnyLogoRgba);
    glfwSetWindowIcon(window, 1, &window_icon);

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    setup_ui_style();
    UiFonts fonts = {};
    load_vietnamese_fonts(&fonts);

    GLuint logo_gl_tex = create_embedded_logo_texture();
    fonts.logo_texture = static_cast<ImTextureID>(static_cast<std::uintptr_t>(logo_gl_tex));

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    AppState state = {};
    init_app_state(&state);
    if (!load_transactions_csv(&state)) {
        set_app_feedback(&state, true, "Không thể đọc dữ liệu từ file monny_data.csv.");
    }

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) != 0) {
            glfwWaitEventsTimeout(0.05);
            continue;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        render_main_window(&state, &fonts);

        ImGui::Render();
        int display_w = 0, display_h = 0;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.94f, 0.96f, 0.98f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    if (logo_gl_tex != 0) {
        glDeleteTextures(1, &logo_gl_tex);
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
