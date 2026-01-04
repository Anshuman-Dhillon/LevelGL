#pragma once
#include "../Graphics/Renderer2D.h"

class Camera2D {
private:
    float x, y;           // Camera position (center)
    float zoom;           // Zoom level (1.0 = normal)
    float viewWidth;      // Viewport width (e.g., 1280)
    float viewHeight;     // Viewport height (e.g., 800)

public:
    Camera2D(float viewW, float viewH);

    // Movement
    void SetPosition(float x, float y);
    void Move(float dx, float dy);

    // Zoom
    void SetZoom(float z);
    void Zoom(float delta);  // Relative zoom

    // Apply to renderer
    void ApplyToRenderer(Renderer2D& renderer) const;

    // Coordinate conversion (for mouse picking in editor)
    void ScreenToWorld(float screenX, float screenY, float& worldX, float& worldY) const;
    void WorldToScreen(float worldX, float worldY, float& screenX, float& screenY) const;

    // Getters
    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetZoom() const { return zoom; }

    // Camera bounds (what's visible)
    void GetBounds(float& left, float& right, float& bottom, float& top) const;

    float GetViewWidth() const { return viewWidth; }
    float GetViewHeight() const { return viewHeight; }
};