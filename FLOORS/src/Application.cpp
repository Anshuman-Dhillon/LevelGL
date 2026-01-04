#include <iostream>
#include <filesystem>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Core/EditorMode.h"
#include "Core/GameMode.h"

namespace fs = std::filesystem;

struct app {
    GLFWwindow* window = nullptr;
    ImGuiIO* io = nullptr;
};

// Global pointers for callbacks
EditorMode* g_editorMode = nullptr;
GameMode* g_gameMode = nullptr;
bool g_isEditorMode = true;

// Mouse button callback
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    // Let ImGui handle it first
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);

    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        return;
    }

    // Get mouse position
    double mouseX, mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);

    // Forward to active mode
    if (g_isEditorMode && g_editorMode) {
        g_editorMode->OnMouseButton(button, action, mouseX, mouseY);
    }
}

// Scroll callback
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    // Let ImGui handle it first
    ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);

    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        return;
    }

    if (g_isEditorMode && g_editorMode) {
        g_editorMode->OnScroll(yoffset);
    }
}

// Key callback
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    // Let ImGui handle it first
    ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);

    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureKeyboard) {
        return;
    }

    if (g_isEditorMode && g_editorMode) {
        g_editorMode->OnKey(key, action);
    }
}

// Character callback for ImGui text input
void char_callback(GLFWwindow* window, unsigned int c) {
    ImGui_ImplGlfw_CharCallback(window, c);
}

bool init(app& application)
{
    if (!glfwInit())
        return false;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    application.window = glfwCreateWindow(1280, 800, "OpenGL Application", nullptr, nullptr);

    if (!application.window)
        return false;

    glfwMakeContextCurrent(application.window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    application.io = &ImGui::GetIO();

    application.io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    application.io->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(application.window, false);  // false = don't install callbacks
    ImGui_ImplOpenGL3_Init("#version 330");

    return true;
}

void cleanup(app* application) {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(application->window);
    glfwTerminate();
}

void BeginDockSpace()
{
    static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_PassthruCentralNode;

    ImGuiWindowFlags window_flags =
        ImGuiWindowFlags_MenuBar |
        ImGuiWindowFlags_NoDocking |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoNavFocus;

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("DockSpaceRoot", nullptr, window_flags);
    ImGui::PopStyleVar(2);

    ImGuiID dockspace_id = ImGui::GetID("MyDockSpace");
    ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);

    ImGui::End();
}

std::vector<std::string> GetItemsInFolder(std::string folder_path) {
    std::vector<std::string> items;

    try {
        for (const auto& entry : fs::directory_iterator(folder_path)) {
            items.push_back(entry.path().filename().string());
        }
    }
    catch (const fs::filesystem_error& e) {
        std::cerr << "Error accessing directory: " << e.what() << std::endl;
    }

    return items;
}

int main(void)
{
    app Application;
    if (!init(Application))
        return -1;

    // Create scenes folder if it doesn't exist
    if (!fs::exists("scenes")) {
        fs::create_directory("scenes");
    }

    Renderer2D renderer;
    renderer.InitLightmap(1280, 800);

    Scene scene("Untitled");

    Camera2D camera(1280, 800);
    camera.SetPosition(640, 400);

    // Mode system
    enum class AppMode { EDITOR, GAME };
    AppMode currentMode = AppMode::EDITOR;

    EditorMode editorMode(&scene, &camera);
    GameMode gameMode(&scene, &camera);

    editorMode.SetWindow(Application.window);

    Mode* activeMode = &editorMode;

    // Set global pointers for callbacks
    g_editorMode = &editorMode;
    g_gameMode = &gameMode;
    g_isEditorMode = true;

    // Set up input callbacks
    glfwSetMouseButtonCallback(Application.window, mouse_button_callback);
    glfwSetScrollCallback(Application.window, scroll_callback);
    glfwSetKeyCallback(Application.window, key_callback);
    glfwSetCharCallback(Application.window, char_callback);

    float lastTime = (float)glfwGetTime();

    while (!glfwWindowShouldClose(Application.window))
    {
        float currentTime = (float)glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        glfwPollEvents();

        if (glfwGetWindowAttrib(Application.window, GLFW_ICONIFIED) != 0) {
            ImGui_ImplGlfw_Sleep(10);
            continue;
        }

        // Mode switching with F5
        static bool f5WasPressed = false;
        bool f5IsPressed = glfwGetKey(Application.window, GLFW_KEY_F5) == GLFW_PRESS;

        if (f5IsPressed && !f5WasPressed) {
            if (currentMode == AppMode::EDITOR) {
                currentMode = AppMode::GAME;
                activeMode = &gameMode;
                g_isEditorMode = false;
            }
            else {
                currentMode = AppMode::EDITOR;
                activeMode = &editorMode;
                g_isEditorMode = true;
            }
        }
        f5WasPressed = f5IsPressed;

        // Handle mouse movement for editor mode
        if (currentMode == AppMode::EDITOR) {
            double mouseX, mouseY;
            glfwGetCursorPos(Application.window, &mouseX, &mouseY);
            editorMode.OnMouseMove(mouseX, mouseY);
        }

        // Update
        activeMode->Update(deltaTime, Application.window);

        // ImGui
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Render
        int display_w, display_h;
        glfwGetFramebufferSize(Application.window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClear(GL_COLOR_BUFFER_BIT);

        activeMode->Render(renderer);
        activeMode->RenderUI();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(Application.window);
    }

    cleanup(&Application);
    return 0;
}