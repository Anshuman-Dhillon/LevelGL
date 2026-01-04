#pragma once
#include "Mode.h"
#include "Gizmo.h"
#include <string>
#include <vector>

class EditorMode : public Mode {
private:
    // Editor state
    bool isPanning;
    double lastMouseX, lastMouseY;
    double currentMouseX, currentMouseY;

    // Window pointer for input handling
    GLFWwindow* window;

    // Gizmo system
    Gizmo* gizmo;

    // For popups
    bool showSaveAsPopup;
    bool showLoadPopup;
    char sceneNameBuf[256];

    // Debug info
    int debugTotalSegments = 0;
    int debugTotalCasters = 0;
    int debugLightsProcessed = 0;
public:
    EditorMode(Scene* s, Camera2D* cam);
    ~EditorMode();

    void SetWindow(GLFWwindow* win) { window = win; }

    void Update(float deltaTime, GLFWwindow* window) override;
    void Render(Renderer2D& renderer) override;
    void RenderUI() override;

    void OnMouseButton(int button, int action, double mouseX, double mouseY) override;
    void OnMouseMove(double mouseX, double mouseY);
    void OnScroll(double yOffset) override;
    void OnKey(int key, int action) override;

private:
    // Helper functions
    void RenderMenuBar();
    void RenderSceneHierarchy();
    void RenderPropertiesPanel();
    void RenderStatsPanel();
    void RenderToolbar();
    void ShowLightingDebug(Renderer2D& renderer,
        const std::vector<LineSegment>& segments,
        const std::vector<ShadowCaster>& casters,
        GameObject* lightObj);
    void HandleCameraControls(float deltaTime, GLFWwindow* window);
    void HandleObjectPicking(float worldX, float worldY);
};