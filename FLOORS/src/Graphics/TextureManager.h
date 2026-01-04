#pragma once

#include <unordered_map>
#include <string>
#include <memory>

#include "Texture.h"

class TextureManager {
private:
    std::unordered_map<std::string, std::unique_ptr<Texture>> textures;

    TextureManager() = default;
public:
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    //singleton pattern
    static TextureManager& GetInstance() {
        static TextureManager instance;
        return instance;
    }

    Texture* Load(const std::string& filepath) {
        //check if already loaded
        if (textures.find(filepath) != textures.end()) {
            return textures[filepath].get();
        }

        //load new texture
        auto tex = std::make_unique<Texture>(filepath.c_str());
        Texture* ptr = tex.get();
        textures[filepath] = std::move(tex);

        return ptr;
    }

    void Clear() {
        textures.clear();
    }

    size_t GetLoadedCount() const {
        return textures.size();
    }
};