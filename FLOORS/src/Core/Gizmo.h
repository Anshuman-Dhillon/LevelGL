#pragma once

#include "../Gameplay/GameObject.h"
#include "../Graphics/Renderer2D.h"
#include "Camera.h"
#include <GLFW/glfw3.h>

enum class GizmoMode {
    NONE,
    TRANSLATE,  // Move
    SCALE,      // Resize
    ROTATE      // Rotate
};

enum class GizmoAxis {
    NONE,
    X,
    Y,
    CENTER,     // For moving entire object
    CORNER_TL,  // Top-left corner for scaling
    CORNER_TR,  // Top-right corner
    CORNER_BL,  // Bottom-left corner
    CORNER_BR   // Bottom-right corner
};

class Gizmo {
private:
    GameObject* targetObject;
    GizmoMode currentMode;
    Camera2D* camera;

    // Interaction state
    bool isDragging;
    GizmoAxis activeAxis;
    float dragStartX, dragStartY;           // World space
    float objectStartX, objectStartY;       // Object's original position
    float objectStartWidth, objectStartHeight;  // Object's original size
    float objectStartRotation;              // Object's original rotation

    // Gizmo visual settings
    float handleSize;           // Size of gizmo handles in screen space
    float selectionOutlineWidth;

    // Helper functions
    bool IsPointInRect(float px, float py, float rx, float ry, float rw, float rh) const;
    GizmoAxis GetHoveredHandle(float worldX, float worldY) const;

public:
    Gizmo(Camera2D* cam);
    ~Gizmo();

    void SetTarget(GameObject* obj);
    GameObject* GetTarget() const { return targetObject; }

    void SetMode(GizmoMode mode) { currentMode = mode; }
    GizmoMode GetMode() const { return currentMode; }

    // Rendering
    void RenderSelectionOutline(Renderer2D& renderer) const;
    void RenderGizmo(Renderer2D& renderer) const;

    // Input handling
    void OnMouseButton(int button, int action, float worldX, float worldY);
    void OnMouseMove(float worldX, float worldY);

    // Check if mouse is over any gizmo handle (to prevent camera pan)
    bool IsMouseOverGizmo(float worldX, float worldY) const;

private:
    void RenderTranslateGizmo(Renderer2D& renderer) const;
    void RenderScaleGizmo(Renderer2D& renderer) const;
    void RenderRotateGizmo(Renderer2D& renderer) const;
};