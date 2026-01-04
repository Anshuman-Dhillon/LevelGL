#include "Scene.h"
#include <fstream>
#include <algorithm>
#include "../../include/nlohmann/json.hpp"

using json = nlohmann::json;

Scene::Scene(const std::string& name) {
    this->name = name;
    selectedObject = nullptr;
}

Scene::~Scene() {
    Clear();
}

GameObject* Scene::AddObject() {
    auto obj = std::make_unique<GameObject>();
    GameObject* ptr = obj.get();

    gameObjects.push_back(std::move(obj));

    return ptr;
}

GameObject* Scene::AddObject(const std::string& name, const std::string tag, float x, float y, float width, float height, float rotation, float tilingX, float tilingY, int layer, const std::string& texturePath) {
    Texture* tex = nullptr;
    if (!texturePath.empty()) {
        tex = TextureManager::GetInstance().Load(texturePath);
    }

    auto obj = std::make_unique<GameObject>(name, tag, x, y, width, height, rotation, tilingX, tilingY, layer, tex, texturePath);
    GameObject* ptr = obj.get();

    gameObjects.push_back(std::move(obj));

    return ptr;
}

void Scene::RemoveObject(GameObject* obj) {
    gameObjects.erase(
        std::remove_if(gameObjects.begin(), gameObjects.end(),
            [obj](const std::unique_ptr<GameObject>& ptr) {
                return ptr.get() == obj;
            }),
        gameObjects.end()
    );

    if (selectedObject == obj) {
        selectedObject = nullptr;
    }
}

void Scene::Clear() {
    gameObjects.clear();
    selectedObject = nullptr;
}

GameObject* Scene::FindByName(const std::string& name) {
    for (auto& obj : gameObjects) {
        if (obj->GetName() == name) {
            return obj.get();
        }
    }
    return nullptr;
}

GameObject* Scene::FindByID(uint32_t id) {
    for (auto& obj : gameObjects) {
        if (obj->GetID() == id) {
            return obj.get();
        }
    }
    return nullptr;
}

std::vector<GameObject*> Scene::FindAllByTag(const std::string& tag) {
    std::vector<GameObject*> result;
    for (auto& obj : gameObjects) {
        if (obj->GetTag() == tag) {
            result.push_back(obj.get());
        }
    }
    return result;
}

void Scene::RenderAll(const Renderer2D& renderer) {
    std::vector<GameObject*> sortedObjects;
    sortedObjects.reserve(gameObjects.size());

    for (const auto& obj : gameObjects) {
        sortedObjects.push_back(obj.get());
    }

    std::sort(sortedObjects.begin(), sortedObjects.end(),
        [](GameObject* a, GameObject* b) {
            return a->GetLayer() < b->GetLayer();
        });

    for (GameObject* obj : sortedObjects) {
        obj->Render(renderer);
    }
}

void Scene::SaveToFile(const std::string& filepath) {
    json sceneData;

    sceneData["name"] = name;
    sceneData["objectCount"] = gameObjects.size();

    sceneData["objects"] = json::array();

    for (const auto& obj : gameObjects) {
        json objData;

        // Identity
        objData["id"] = obj->GetID();
        objData["name"] = obj->GetName();
        objData["tag"] = obj->GetTag();

        // Transform
        objData["x"] = obj->GetX();
        objData["y"] = obj->GetY();
        objData["width"] = obj->GetWidth();
        objData["height"] = obj->GetHeight();
        objData["rotation"] = obj->GetRotation();

        // Rendering
        objData["tilingX"] = obj->GetTilingX();
        objData["tilingY"] = obj->GetTilingY();
        objData["layer"] = obj->GetLayer();

        // Color
        Color col = obj->GetColor();
        objData["color"] = { col.r, col.g, col.b, col.a };

        // State
        objData["active"] = obj->IsActive();
        objData["hasCollision"] = obj->CanCollide();
        objData["castsShadows"] = obj->CastsShadows();

        // Texture filepath
        objData["texture"] = obj->GetTexturePath();

        // FIXED: Save light component data
        objData["isLightSource"] = obj->IsLight();
        if (obj->IsLight()) {
            Light& light = obj->GetLight();
            objData["lightColor"] = { light.color.r, light.color.g, light.color.b };
            objData["lightRadius"] = light.radius;
            objData["lightIntensity"] = light.intensity;
        }

        sceneData["objects"].push_back(objData);
    }

    std::ofstream file(filepath);
    if (file.is_open()) {
        file << sceneData.dump(4);
        file.close();
        std::cout << "Scene saved to: " << filepath << std::endl;
    }
    else {
        std::cerr << "Failed to save scene to: " << filepath << std::endl;
    }
}

void Scene::LoadFromFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Failed to load scene from: " << filepath << std::endl;
        return;
    }

    json sceneData;
    try {
        file >> sceneData;
    }
    catch (json::exception& e) {
        std::cerr << "JSON parse error: " << e.what() << std::endl;
        return;
    }

    Clear();

    name = sceneData["name"];

    for (const auto& objData : sceneData["objects"]) {
        std::string texPath = objData["texture"];
        Texture* tex = nullptr;
        if (!texPath.empty()) {
            tex = TextureManager::GetInstance().Load(texPath);
        }

        auto obj = std::make_unique<GameObject>(
            objData["name"],
            objData["tag"],
            objData["x"],
            objData["y"],
            objData["width"],
            objData["height"],
            objData["rotation"],
            objData["tilingX"],
            objData["tilingY"],
            objData["layer"],
            tex,
            texPath
        );

        // Restore properties
        obj->SetActive(objData["active"]);
        obj->SetCollision(objData["hasCollision"]);

        // FIXED: Properly restore shadow casting state
        bool castsShadows = objData["castsShadows"];
        obj->SetCastsShadows(castsShadows);
        if (castsShadows) {
            obj->GenerateBoxShadow();  // Regenerate shadow geometry
        }

        // Restore color
        auto colorArray = objData["color"];
        obj->SetColor(Color(colorArray[0], colorArray[1], colorArray[2], colorArray[3]));

        // FIXED: Restore light component
        if (objData.contains("isLightSource") && objData["isLightSource"]) {
            Light& light = obj->GetLight();
            light.enabled = true;

            if (objData.contains("lightColor")) {
                auto lightColor = objData["lightColor"];
                light.color = Color(lightColor[0], lightColor[1], lightColor[2], 1.0f);
            }
            if (objData.contains("lightRadius")) {
                light.radius = objData["lightRadius"];
            }
            if (objData.contains("lightIntensity")) {
                light.intensity = objData["lightIntensity"];
            }
        }

        gameObjects.push_back(std::move(obj));
    }

    std::cout << "Scene loaded from: " << filepath << std::endl;
    std::cout << "Loaded " << gameObjects.size() << " objects" << std::endl;
}