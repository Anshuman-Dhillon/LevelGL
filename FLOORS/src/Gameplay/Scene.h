#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <vector>
#include <unordered_map>
#include <memory>

#include "GameObject.h"
#include "../Graphics/TextureManager.h"


class Scene {
private:
    std::string name;
    std::vector<std::unique_ptr<GameObject>> gameObjects;

    GameObject* selectedObject;
public:
    Scene(const std::string& name);
    ~Scene();

    GameObject* AddObject();
    GameObject* AddObject(const std::string& name, const std::string tag, float x, float y, float width, float height, float rotation, float tilingX, float tilingY, int layer, const std::string& texturePath);
    void RemoveObject(GameObject* obj);
    void Clear();

    GameObject* FindByName(const std::string& name);
    GameObject* FindByID(uint32_t id);
    std::vector<GameObject*> FindAllByTag(const std::string& tag);

    void RenderAll(const Renderer2D& renderer);

    // Serialization
    void SaveToFile(const std::string& filepath);
    void LoadFromFile(const std::string& filepath);

    GameObject* GetSelectedObject() { return selectedObject; }
    void SetSelectedObject(GameObject* obj) { selectedObject = obj; }
    const std::vector<std::unique_ptr<GameObject>>& GetObjects() const { return gameObjects; }

    const std::string& GetName() const { return name; }
    void SetName(const std::string& name) { this->name = name; }
    size_t GetObjectCount() const { return gameObjects.size(); }
};