#include "Lighting.h"
#include <iostream>

Lighting::Lighting() {
    // For now, we'll use simple shaders
    // TODO: Create proper light/shadow shaders

    const char* lightVertexShader = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec2 aTexCoord;
        
        out vec2 TexCoord;
        
        uniform mat4 projection;
        uniform mat4 model;
        
        void main() {
            gl_Position = projection * model * vec4(aPos, 1.0);
            TexCoord = aTexCoord;
        }
    )";

    const char* lightFragmentShader = R"(
        #version 330 core
        out vec4 FragColor;
        
        in vec2 TexCoord;
        
        uniform vec3 lightColor;
        uniform float intensity;
        
        void main() {
            // Simple radial gradient for now
            float dist = length(TexCoord - vec2(0.5, 0.5));
            float falloff = 1.0 - smoothstep(0.0, 0.5, dist);
            
            FragColor = vec4(lightColor * intensity * falloff, falloff);
        }
    )";

    lightShader = new Shader(lightVertexShader, lightFragmentShader);

    std::cout << "[LightingSystem] Initialized" << std::endl;
}

Lighting::~Lighting() {
    delete lightShader;
}

void Lighting::RenderLighting(Scene& scene, const Renderer2D& renderer) {
    // Find all light sources
    std::vector<GameObject*> lights = scene.FindAllByTag("Light");

    if (lights.empty()) {
        return;  // No lights to render
    }

    // Find all shadow casters
    std::vector<GameObject*> shadowCasters;
    for (const auto& obj : scene.GetObjects()) {
        if (obj->CastsShadows() && obj->IsActive()) {
            shadowCasters.push_back(obj.get());
        }
    }

    // Enable blending for lights
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);  // Additive blending

    // Render each light
    for (GameObject* light : lights) {
        if (light->IsActive()) {
            RenderLight(light, scene);
            // TODO: RenderShadows(light, shadowCasters);
        }
    }

    // Restore normal blending
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void Lighting::RenderLight(GameObject* light, const Scene& scene) {
    // For now, just render a simple circular light
    // TODO: Implement proper lighting with shadows

    // This is a placeholder - you'll expand this
    std::cout << "[Light] Rendering light at (" << light->GetX() << ", " << light->GetY() << ")" << std::endl;
}

void Lighting::RenderShadows(GameObject* light, const std::vector<GameObject*>& shadowCasters) {
    // TODO: Implement shadow casting
    // This is where the complex shadow algorithm goes
}