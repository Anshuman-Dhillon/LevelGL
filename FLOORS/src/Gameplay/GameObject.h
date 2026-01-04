#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <string>

#include "../Graphics/Texture.h"
#include "../Graphics/Renderer2D.h"
#include "../Graphics/Color.h"

struct Light {
    bool enabled;
    Color color;
    float radius;
    float intensity;
    float angle;      // For flashlights
    float direction;  // For flashlights

    Light() : enabled(false), color(Color::White()), radius(100.0f), intensity(1.0f), angle(0.0f), direction(0.0f) {}
};

class GameObject {
private:
	uint32_t id;
    std::string name;
    std::string tag;
    static uint32_t nextID;

	float x, y;
	float width, height;
    float rotation;

    float tilingX, tilingY;
    Texture* texture;
    std::string texture_path;
    Color color;
    int layer;

    bool isActive;
    bool canCollide;
    bool castShadow;
    Light light;

    std::vector<LineSegment> shadowSegments;
public:
    GameObject();
    GameObject(const std::string& name, const std::string tag, float x, float y, float width, float height, float rotation, float tilingX, float tilingY, int layer, Texture* texture, const std::string& texPath);
    ~GameObject();

    void Render(const Renderer2D& renderer) const;

    // Getters
    uint32_t GetID() const { return id; }
    const std::string& GetName() const { return name; }
    const std::string& GetTag() const { return tag; }
    float GetX() const { return x; }
    float GetY() const { return y; }
    float GetWidth() const { return width; }
    float GetHeight() const { return height; }
    float GetRotation() const { return rotation; }
    float GetTilingX() const { return tilingX; }
    float GetTilingY() const { return tilingY; }
    Texture* GetTexture() const { return texture; }
    const std::string& GetTexturePath() const { return texture_path; }
    Color GetColor() const { return color; }
    int GetLayer() const { return layer; }
    bool IsActive() const { return isActive; }
    bool CanCollide() const { return canCollide; }
    bool CastsShadows() const { return castShadow; }
    Light& GetLight() { return light; }
    bool IsLight() const { return light.enabled; }

    // Setters
    void SetName(const std::string& n) { name = n; }
    void SetTag(const std::string& t) { tag = t; }
    void SetPosition(float x, float y);
    void SetSize(float width, float height);
    void SetRotation(float rot);
    void SetTiling(float tilingX, float tilingY);
    void SetActive(bool active) { isActive = active; }
    void SetColor(const Color& col) { color = col; }
    void SetTexture(Texture* tex) { texture = tex; }
    void SetTexturePath(const std::string& tex) { texture_path = tex; }
    void SetLayer(int l) { layer = l; }
    void SetCollision(bool enabled) { canCollide = enabled; }
    void SetCastsShadows(bool casts) { castShadow = casts; }

    void AddShadowSegment(float x1, float y1, float x2, float y2);
    void ClearShadowSegments();
    const std::vector<LineSegment>& GetShadowSegments() const { return shadowSegments; }
    void GenerateBoxShadow();
};