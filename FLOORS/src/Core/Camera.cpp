#include "Camera.h"

Camera2D::Camera2D(float viewW, float viewH) {
	viewWidth = viewW;
	viewHeight = viewH;
	x = viewW * 0.5f;
	y = viewH * 0.5f;
	zoom = 1.0f;
}

void Camera2D::SetPosition(float x, float y) {
	this->x = x;
	this->y = y;
}

void Camera2D::Move(float dx, float dy) {
	Camera2D::SetPosition(x + dx, y + dy);
}

void Camera2D::SetZoom(float z) {
	const float MIN_ZOOM = 0.1f;
	const float MAX_ZOOM = 5.0f;

	zoom = z;

	if (zoom < MIN_ZOOM) zoom = MIN_ZOOM;
	if (zoom > MAX_ZOOM) zoom = MAX_ZOOM;
}

void Camera2D::Zoom(float delta) {
	SetZoom(zoom + delta);
}

void Camera2D::ApplyToRenderer(Renderer2D& renderer) const{
	float left, right, bottom, top;
	GetBounds(left, right, bottom, top);
	
	renderer.SetProjection(left, right, bottom, top);
}

void Camera2D::ScreenToWorld(float screenX, float screenY, float& worldX, float& worldY) const {
	float left, right, bottom, top;
	GetBounds(left, right, bottom, top);

	// Normalize screen coordinates (0.0 to 1.0)
	float normalizedX = screenX / viewWidth;
	float normalizedY = screenY / viewHeight;

	// Flip Y because screen Y goes down, world Y goes up
	normalizedY = 1.0f - normalizedY;

	// Map to world coordinates
	worldX = left + normalizedX * (right - left);
	worldY = bottom + normalizedY * (top - bottom);
}

void Camera2D::WorldToScreen(float worldX, float worldY, float& screenX, float& screenY) const {
	float left, right, bottom, top;
	GetBounds(left, right, bottom, top);

	// Normalize world position relative to visible bounds (0.0 to 1.0)
	float normalizedX = (worldX - left) / (right - left);
	float normalizedY = (worldY - bottom) / (top - bottom);

	// Convert to screen pixels
	screenX = normalizedX * viewWidth;

	// Flip Y because screen Y goes down, world Y goes up
	screenY = (1.0f - normalizedY) * viewHeight;
}

void Camera2D::GetBounds(float& left, float& right, float& bottom, float& top) const {
	float halfWidth = (viewWidth / zoom) * 0.5f;
	float halfHeight = (viewHeight / zoom) * 0.5f;

	left = x - halfWidth;
	right = x + halfWidth;
	bottom = y - halfHeight;
	top = y + halfHeight;
}