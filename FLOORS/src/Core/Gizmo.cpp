#include "Gizmo.h"
#include <cmath>

Gizmo::Gizmo(Camera2D* cam)
    : targetObject(nullptr), currentMode(GizmoMode::TRANSLATE), camera(cam),
    isDragging(false), activeAxis(GizmoAxis::NONE),
    dragStartX(0), dragStartY(0),
    objectStartX(0), objectStartY(0),
    objectStartWidth(0), objectStartHeight(0),
    objectStartRotation(0),
    handleSize(12.0f), selectionOutlineWidth(2.0f)
{
}

Gizmo::~Gizmo() {
}

void Gizmo::SetTarget(GameObject* obj) {
    targetObject = obj;
    isDragging = false;
    activeAxis = GizmoAxis::NONE;
}

bool Gizmo::IsPointInRect(float px, float py, float rx, float ry, float rw, float rh) const {
    return px >= rx - rw * 0.5f && px <= rx + rw * 0.5f &&
        py >= ry - rh * 0.5f && py <= ry + rh * 0.5f;
}

// Helper to rotate a point around origin
void RotatePoint(float& x, float& y, float cx, float cy, float angleDeg) {
    float angleRad = angleDeg * 3.14159265f / 180.0f;
    float cosA = cosf(angleRad);
    float sinA = sinf(angleRad);

    float dx = x - cx;
    float dy = y - cy;

    x = cx + (dx * cosA - dy * sinA);
    y = cy + (dx * sinA + dy * cosA);
}

GizmoAxis Gizmo::GetHoveredHandle(float worldX, float worldY) const {
    if (!targetObject) return GizmoAxis::NONE;

    float objX = targetObject->GetX();
    float objY = targetObject->GetY();
    float objW = targetObject->GetWidth();
    float objH = targetObject->GetHeight();
    float objRot = targetObject->GetRotation();

    // Convert handle size from screen space to world space
    float worldHandleSize = handleSize / camera->GetZoom();

    if (currentMode == GizmoMode::TRANSLATE) {
        // Check center handle (for moving entire object)
        if (IsPointInRect(worldX, worldY, objX, objY, worldHandleSize, worldHandleSize)) {
            return GizmoAxis::CENTER;
        }

        // For rotated objects, we need to rotate the handle positions
        float xHandleX = objX + objW * 0.5f + worldHandleSize;
        float xHandleY = objY;
        RotatePoint(xHandleX, xHandleY, objX, objY, objRot);

        if (IsPointInRect(worldX, worldY, xHandleX, xHandleY, worldHandleSize, worldHandleSize)) {
            return GizmoAxis::X;
        }

        float yHandleX = objX;
        float yHandleY = objY + objH * 0.5f + worldHandleSize;
        RotatePoint(yHandleX, yHandleY, objX, objY, objRot);

        if (IsPointInRect(worldX, worldY, yHandleX, yHandleY, worldHandleSize, worldHandleSize)) {
            return GizmoAxis::Y;
        }
    }
    else if (currentMode == GizmoMode::SCALE) {
        // Check corner handles for scaling (affected by rotation)
        float hw = objW * 0.5f;
        float hh = objH * 0.5f;

        // Define corners in local space, then rotate them
        float corners[4][2] = {
            {objX - hw, objY + hh},  // Top-left
            {objX + hw, objY + hh},  // Top-right
            {objX - hw, objY - hh},  // Bottom-left
            {objX + hw, objY - hh}   // Bottom-right
        };

        GizmoAxis axes[4] = {
            GizmoAxis::CORNER_TL,
            GizmoAxis::CORNER_TR,
            GizmoAxis::CORNER_BL,
            GizmoAxis::CORNER_BR
        };

        for (int i = 0; i < 4; i++) {
            float cornerX = corners[i][0];
            float cornerY = corners[i][1];
            RotatePoint(cornerX, cornerY, objX, objY, objRot);

            if (IsPointInRect(worldX, worldY, cornerX, cornerY, worldHandleSize, worldHandleSize)) {
                return axes[i];
            }
        }
    }
    else if (currentMode == GizmoMode::ROTATE) {
        // Check rotation handle (circular handle at top, rotates with object)
        float rotHandleX = objX;
        float rotHandleY = objY + objH * 0.5f + worldHandleSize * 2.0f;
        RotatePoint(rotHandleX, rotHandleY, objX, objY, objRot);

        float dx = worldX - rotHandleX;
        float dy = worldY - rotHandleY;
        float distSq = dx * dx + dy * dy;

        if (distSq <= (worldHandleSize * worldHandleSize)) {
            return GizmoAxis::CENTER;
        }
    }

    return GizmoAxis::NONE;
}

bool Gizmo::IsMouseOverGizmo(float worldX, float worldY) const {
    if (!targetObject) return false;
    return GetHoveredHandle(worldX, worldY) != GizmoAxis::NONE;
}

void Gizmo::OnMouseButton(int button, int action, float worldX, float worldY) {
    if (!targetObject) return;
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;

    if (action == GLFW_PRESS) {
        activeAxis = GetHoveredHandle(worldX, worldY);

        if (activeAxis != GizmoAxis::NONE) {
            isDragging = true;
            dragStartX = worldX;
            dragStartY = worldY;
            objectStartX = targetObject->GetX();
            objectStartY = targetObject->GetY();
            objectStartWidth = targetObject->GetWidth();
            objectStartHeight = targetObject->GetHeight();
            objectStartRotation = targetObject->GetRotation();
        }
    }
    else if (action == GLFW_RELEASE) {
        isDragging = false;
        activeAxis = GizmoAxis::NONE;
    }
}

void Gizmo::OnMouseMove(float worldX, float worldY) {
    if (!targetObject || !isDragging) return;

    float deltaX = worldX - dragStartX;
    float deltaY = worldY - dragStartY;

    if (currentMode == GizmoMode::TRANSLATE) {
        if (activeAxis == GizmoAxis::CENTER) {
            // Move entire object
            targetObject->SetPosition(objectStartX + deltaX, objectStartY + deltaY);
        }
        else if (activeAxis == GizmoAxis::X) {
            // Move only on X axis
            targetObject->SetPosition(objectStartX + deltaX, objectStartY);
        }
        else if (activeAxis == GizmoAxis::Y) {
            // Move only on Y axis
            targetObject->SetPosition(objectStartX, objectStartY + deltaY);
        }
    }
    else if (currentMode == GizmoMode::SCALE) {
        // Reduced sensitivity for scaling (was 2.0, now 1.0)
        float scaleFactor = 1.0f;

        // Scale based on which corner is being dragged
        float newWidth = objectStartWidth;
        float newHeight = objectStartHeight;
        float newX = objectStartX;
        float newY = objectStartY;

        switch (activeAxis) {
        case GizmoAxis::CORNER_BR:
            // Bottom-right: increase size, move center
            newWidth = objectStartWidth + deltaX * scaleFactor;
            newHeight = objectStartHeight + deltaY * scaleFactor;
            newX = objectStartX + deltaX * scaleFactor * 0.5f;
            newY = objectStartY + deltaY * scaleFactor * 0.5f;
            break;
        case GizmoAxis::CORNER_BL:
            // Bottom-left: change width negatively, height positively
            newWidth = objectStartWidth - deltaX * scaleFactor;
            newHeight = objectStartHeight + deltaY * scaleFactor;
            newX = objectStartX + deltaX * scaleFactor * 0.5f;
            newY = objectStartY + deltaY * scaleFactor * 0.5f;
            break;
        case GizmoAxis::CORNER_TR:
            // Top-right: width positively, height negatively
            newWidth = objectStartWidth + deltaX * scaleFactor;
            newHeight = objectStartHeight - deltaY * scaleFactor;
            newX = objectStartX + deltaX * scaleFactor * 0.5f;
            newY = objectStartY + deltaY * scaleFactor * 0.5f;
            break;
        case GizmoAxis::CORNER_TL:
            // Top-left: both negative
            newWidth = objectStartWidth - deltaX * scaleFactor;
            newHeight = objectStartHeight - deltaY * scaleFactor;
            newX = objectStartX + deltaX * scaleFactor * 0.5f;
            newY = objectStartY + deltaY * scaleFactor * 0.5f;
            break;
        }

        // Enforce minimum size
        if (newWidth < 10.0f) newWidth = 10.0f;
        if (newHeight < 10.0f) newHeight = 10.0f;

        targetObject->SetSize(newWidth, newHeight);
        targetObject->SetPosition(newX, newY);
    }
    else if (currentMode == GizmoMode::ROTATE) {
        if (activeAxis == GizmoAxis::CENTER) {
            // Calculate angle from object center to current mouse position
            float objX = targetObject->GetX();
            float objY = targetObject->GetY();

            // Get angle from center to current mouse
            float currentAngle = atan2f(worldY - objY, worldX - objX) * 180.0f / 3.14159265f;

            // Get angle from center to drag start
            float startAngle = atan2f(dragStartY - objY, dragStartX - objX) * 180.0f / 3.14159265f;

            // Calculate rotation delta
            float angleDelta = currentAngle - startAngle;

            // Apply rotation
            float newRotation = objectStartRotation + angleDelta;

            // Normalize to 0-360 range
            while (newRotation < 0) newRotation += 360.0f;
            while (newRotation >= 360.0f) newRotation -= 360.0f;

            targetObject->SetRotation(newRotation);
        }
    }
}

void Gizmo::RenderSelectionOutline(Renderer2D& renderer) const {
    if (!targetObject) return;

    float objX = targetObject->GetX();
    float objY = targetObject->GetY();
    float objW = targetObject->GetWidth();
    float objH = targetObject->GetHeight();

    // Draw white outline around selected object
    float outlineThickness = selectionOutlineWidth / camera->GetZoom();
    Color white(1.0f, 1.0f, 1.0f, 1.0f);

    float hw = objW * 0.5f;
    float hh = objH * 0.5f;

    // Draw four lines forming a rectangle
    // Top
    renderer.DrawQuad(nullptr, objX, objY + hh + outlineThickness * 0.5f,
        objW + outlineThickness * 2, outlineThickness, 0, 1, 1, white);
    // Bottom
    renderer.DrawQuad(nullptr, objX, objY - hh - outlineThickness * 0.5f,
        objW + outlineThickness * 2, outlineThickness, 0, 1, 1, white);
    // Left
    renderer.DrawQuad(nullptr, objX - hw - outlineThickness * 0.5f, objY,
        outlineThickness, objH, 0, 1, 1, white);
    // Right
    renderer.DrawQuad(nullptr, objX + hw + outlineThickness * 0.5f, objY,
        outlineThickness, objH, 0, 1, 1, white);
}

void Gizmo::RenderGizmo(Renderer2D& renderer) const {
    if (!targetObject) return;

    switch (currentMode) {
    case GizmoMode::TRANSLATE:
        RenderTranslateGizmo(renderer);
        break;
    case GizmoMode::SCALE:
        RenderScaleGizmo(renderer);
        break;
    case GizmoMode::ROTATE:
        RenderRotateGizmo(renderer);
        break;
    }
}

void Gizmo::RenderTranslateGizmo(Renderer2D& renderer) const {
    float objX = targetObject->GetX();
    float objY = targetObject->GetY();
    float objW = targetObject->GetWidth();
    float objH = targetObject->GetHeight();
    float objRot = targetObject->GetRotation();

    float worldHandleSize = handleSize / camera->GetZoom();

    // Center handle (yellow square)
    Color centerColor(1.0f, 1.0f, 0.0f, 1.0f);
    renderer.DrawQuad(nullptr, objX, objY, worldHandleSize, worldHandleSize, 0, 1, 1, centerColor);

    // X axis (red) - rotated
    Color xColor(1.0f, 0.0f, 0.0f, 1.0f);
    float xLineLength = objW * 0.5f + worldHandleSize * 2;

    // Calculate rotated line position
    float xLineX = objX + xLineLength * 0.5f;
    float xLineY = objY;
    RotatePoint(xLineX, xLineY, objX, objY, objRot);

    renderer.DrawQuad(nullptr, xLineX, xLineY, xLineLength, worldHandleSize * 0.2f, objRot, 1, 1, xColor);

    float xHandleX = objX + objW * 0.5f + worldHandleSize;
    float xHandleY = objY;
    RotatePoint(xHandleX, xHandleY, objX, objY, objRot);
    renderer.DrawQuad(nullptr, xHandleX, xHandleY, worldHandleSize, worldHandleSize, 0, 1, 1, xColor);

    // Y axis (green) - rotated
    Color yColor(0.0f, 1.0f, 0.0f, 1.0f);
    float yLineLength = objH * 0.5f + worldHandleSize * 2;

    float yLineX = objX;
    float yLineY = objY + yLineLength * 0.5f;
    RotatePoint(yLineX, yLineY, objX, objY, objRot);

    renderer.DrawQuad(nullptr, yLineX, yLineY, worldHandleSize * 0.2f, yLineLength, objRot, 1, 1, yColor);

    float yHandleX = objX;
    float yHandleY = objY + objH * 0.5f + worldHandleSize;
    RotatePoint(yHandleX, yHandleY, objX, objY, objRot);
    renderer.DrawQuad(nullptr, yHandleX, yHandleY, worldHandleSize, worldHandleSize, 0, 1, 1, yColor);
}

void Gizmo::RenderScaleGizmo(Renderer2D& renderer) const {
    float objX = targetObject->GetX();
    float objY = targetObject->GetY();
    float objW = targetObject->GetWidth();
    float objH = targetObject->GetHeight();
    float objRot = targetObject->GetRotation();

    float worldHandleSize = handleSize / camera->GetZoom();
    Color handleColor(0.0f, 0.5f, 1.0f, 1.0f); // Blue

    float hw = objW * 0.5f;
    float hh = objH * 0.5f;

    // Draw corner handles at rotated positions
    float corners[4][2] = {
        {objX - hw, objY + hh},  // Top-left
        {objX + hw, objY + hh},  // Top-right
        {objX - hw, objY - hh},  // Bottom-left
        {objX + hw, objY - hh}   // Bottom-right
    };

    for (int i = 0; i < 4; i++) {
        float cornerX = corners[i][0];
        float cornerY = corners[i][1];
        RotatePoint(cornerX, cornerY, objX, objY, objRot);
        renderer.DrawQuad(nullptr, cornerX, cornerY, worldHandleSize, worldHandleSize, 0, 1, 1, handleColor);
    }
}

void Gizmo::RenderRotateGizmo(Renderer2D& renderer) const {
    float objX = targetObject->GetX();
    float objY = targetObject->GetY();
    float objH = targetObject->GetHeight();
    float objRot = targetObject->GetRotation();

    float worldHandleSize = handleSize / camera->GetZoom();
    Color handleColor(1.0f, 0.0f, 1.0f, 1.0f); // Magenta

    // Rotation handle at top (rotates with object)
    float rotHandleX = objX;
    float rotHandleY = objY + objH * 0.5f + worldHandleSize * 2.0f;
    RotatePoint(rotHandleX, rotHandleY, objX, objY, objRot);

    // Draw line from object to handle (rotated)
    float lineX = objX;
    float lineY = objY + objH * 0.5f + worldHandleSize;
    RotatePoint(lineX, lineY, objX, objY, objRot);

    renderer.DrawQuad(nullptr, lineX, lineY, worldHandleSize * 0.2f, worldHandleSize, objRot, 1, 1, handleColor);

    // Draw circular handle
    renderer.DrawQuad(nullptr, rotHandleX, rotHandleY, worldHandleSize, worldHandleSize, 0, 1, 1, handleColor);
}