#include <iostream>
#include <cstring>
#include "Renderer2D.h"

Renderer2D::Renderer2D() {
    // quad vertices (position + texture coords)
    float vertices[20] = {
        // x,     y,    z,    u,    v
        -0.5f, -0.5f, 0.0f, 0.0f, 0.0f,  // 0: Bottom-left
         0.5f, -0.5f, 0.0f, 1.0f, 0.0f,  // 1: Bottom-right
         0.5f,  0.5f, 0.0f, 1.0f, 1.0f,  // 2: Top-right
        -0.5f,  0.5f, 0.0f, 0.0f, 1.0f   // 3: Top-left
    };

    // indices for two triangles
    unsigned int indices[6] = {
        0, 1, 2,  // Triangle 1
        2, 3, 0   // Triangle 2
    };

    //generate and bind VAO
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    //generate and bind VBO
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    //generate and bind EBO
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    //set vertex attributes
    // Position attribute (location 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    //TexCoord attribute (location 1)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);

    const char* vertexSource = R"(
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

    const char* fragmentSource = R"(
        #version 330 core
        out vec4 FragColor;
        
        in vec2 TexCoord;
        
        uniform sampler2D textureSampler;
        uniform vec2 tiling;
        uniform vec4 color;
        uniform bool hasTexture;
        
        void main() {
            vec2 tiledUV = TexCoord * tiling;
            
            if (hasTexture) {
                vec4 texColor = texture(textureSampler, tiledUV);
                FragColor = texColor * color;
            } else {
                FragColor = color;
            }
        }
    )";

    const char* lightVertexSource = R"(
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

    const char* lightFragmentSource = R"(
        #version 330 core
        out vec4 FragColor;

        in vec2 TexCoord;

        uniform vec3 lightColor;
        uniform float intensity;
        uniform float falloffStart;

        void main() {
            vec2 center = vec2(0.5, 0.5);
            float dist = length(TexCoord - center) * 2.0; 

            // Discard pixels outside circular radius
            if (dist > 1.0) discard; 

            float attenuation;
            if (dist < falloffStart) {
                // FIXED: Apply smooth gradient even in the core
                // This prevents the white center
                attenuation = 1.0 - (dist / falloffStart) * 0.3;  // 70%-100% brightness
            } else {
                float normalizedDist = (dist - falloffStart) / (1.0 - falloffStart);
                attenuation = 1.0 / (1.0 + normalizedDist * normalizedDist * 20.0);
                attenuation *= (1.0 - normalizedDist);
            }

            // Apply color from the very start
            vec3 finalColor = lightColor * intensity * attenuation;
            FragColor = vec4(finalColor, 1.0);
        }
    )";

    lightShader = new Shader(lightVertexSource, lightFragmentSource);
    shader = new Shader(vertexSource, fragmentSource);

    // Create fullscreen quad for applying lightmap
    float quadVerts[] = {
        -1.0f,  1.0f,  // Top-left
        -1.0f, -1.0f,  // Bottom-left
         1.0f, -1.0f,  // Bottom-right
         1.0f,  1.0f   // Top-right
    };

    unsigned int quadIndices[] = { 0, 1, 2, 2, 3, 0 };

    glGenVertexArrays(1, &fullscreenVAO);
    glGenBuffers(1, &fullscreenVBO);
    glGenBuffers(1, &fullscreenEBO);

    glBindVertexArray(fullscreenVAO);

    glBindBuffer(GL_ARRAY_BUFFER, fullscreenVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, fullscreenEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(quadIndices), quadIndices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    const char* lightVertexWorldSpace = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec2 aTexCoord;

        out vec2 WorldPos;
        out vec2 LightCenter;

        uniform mat4 projection;
        uniform mat4 model;
        uniform vec2 lightPos;

        void main() {
            vec4 worldPos = model * vec4(aPos, 1.0);
            gl_Position = projection * worldPos;
        
            WorldPos = worldPos.xy;
            LightCenter = lightPos;
        }
    )";

    const char* lightFragmentWorldSpace = R"(
    #version 330 core
    out vec4 FragColor;

    in vec2 WorldPos;
    in vec2 LightCenter;

    uniform vec3 lightColor;
    uniform float intensity;
    uniform float radius;

    void main() {
        // Calculate distance in world space
        float dist = length(WorldPos - LightCenter);
        
        // Normalize distance by radius
        float t = dist / radius;
        
        // If outside radius, discard
        if (t > 1.0) discard;
        
        // Smooth falloff - quadratic for natural look
        float attenuation = 1.0 - (t * t);
        attenuation = attenuation * attenuation; // Square again for smoother falloff
        
        // Apply intensity (just scales brightness, doesn't affect falloff shape)
        vec3 finalColor = lightColor * (intensity * attenuation);
        
        FragColor = vec4(finalColor, 1.0);
    }
)";

    // Initialize the shader (add after creating the original lightShader):
    lightShaderWorldSpace = new Shader(lightVertexWorldSpace, lightFragmentWorldSpace);

    const char* shadowVertexSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;  // xy = position, z = near(0) or far(1)
    
        uniform mat4 projection;
        uniform vec2 lightPos;
    
        void main() {
            vec2 pos = aPos.xy;
        
            // If z==1, project to infinity away from light
            if (aPos.z > 0.5) {
                vec2 dir = normalize(pos - lightPos);
                // Project far away
                gl_Position = projection * vec4(pos + dir * 5000.0, 0.0, 1.0);
            } else {
                // Near vertex stays in place
                gl_Position = projection * vec4(pos, 0.0, 1.0);
            }
        }
    )";

    const char* shadowFragmentSource = R"(
        #version 330 core
        out vec4 FragColor;
    
        void main() {
            // Write 0 to alpha (block light), leave color alone
            FragColor = vec4(0.0, 0.0, 0.0, 0.0);
        }
    )";

    shadowShader = new Shader(shadowVertexSource, shadowFragmentSource);

    // Create VAO for shadow geometry
    glGenVertexArrays(1, &shadowVAO);
    glGenBuffers(1, &shadowVBO);

    glBindVertexArray(shadowVAO);
    glBindBuffer(GL_ARRAY_BUFFER, shadowVBO);

    // Position attribute (xyz)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    // Shader for applying lightmap
    const char* fsVert = R"(
        #version 330 core
        layout (location = 0) in vec2 aPos;
        out vec2 TexCoord;
        
        void main() {
            gl_Position = vec4(aPos, 0.0, 1.0);
            TexCoord = aPos * 0.5 + 0.5;  // Map -1..1 to 0..1
        }
    )";

    const char* fsFrag = R"(
        #version 330 core
        in vec2 TexCoord;
        out vec4 FragColor;

        uniform sampler2D lightmap;
        uniform vec3 ambient;

        void main() {
            // Get accumulated light (HDR values)
            vec3 light = texture(lightmap, TexCoord).rgb;
    
            // Add ambient in HDR space
            vec3 hdr = ambient + light;
    
            // Tone mapping (Reinhard) - compress HDR to [0,1]
            vec3 mapped = hdr / (hdr + vec3(1.0));
    
            // Gamma correction
            mapped = pow(mapped, vec3(1.0 / 2.2));
    
            // Output for multiplication with scene
            FragColor = vec4(mapped, 1.0);
        }
    )";

    lightmapApplyShader = new Shader(fsVert, fsFrag);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    lightmapFBO = 0;
    lightmapTexture = 0;
}

Renderer2D::~Renderer2D() {
	glDeleteVertexArrays(1, &vao);
	glDeleteBuffers(1, &vbo);
	glDeleteBuffers(1, &ebo);
    delete lightShaderWorldSpace;
}

void Renderer2D::SetProjection(float left, float right, float bottom, float top) noexcept {
    float projection[16] = {
                   2.0f / (right - left),                                        0.0f,      0.0f,     0.0f,
                                    0.0f,                       2.0f / (top - bottom),      0.0f,     0.0f,
                                    0.0f,                                        0.0f,     -1.0f,     0.0f,
        -(right + left) / (right - left),            -(top + bottom) / (top - bottom),      0.0f,     1.0f
    };

    memcpy(currentProjection, &projection, sizeof(projection));

    // Send to main shader
    shader->use();
    shader->SetMat4("projection", projection);

    // Send to light shader
    lightShader->use();
    lightShader->SetMat4("projection", projection);

    // Send to shadow shader
    shadowShader->use();
    shadowShader->SetMat4("projection", projection);
}

void Renderer2D::DrawQuad(Texture* Texture, float x, float y, float width, float height, float rot, float tilingX, float tilingY, const Color& color) const noexcept {
    float rad = rot * (3.14159f / 180.0f);
    float cR = cos(rad);
    float sR = sin(rad);

    float model[16] = {
          width * cR,    width * sR,     0,    0,
        -height * sR,   height * cR,     0,    0,
                   0,             0,     1,    0,
                   x,             y,     0,    1
    };

    //activate shader and set uniforms
    shader->use();
    shader->SetMat4("model", model);
    shader->SetVec4("color", color.r, color.g, color.b, color.a);

    if (Texture) {
        shader->SetBool("hasTexture", true);
        shader->SetInt("textureSampler", 0);
        shader->SetVec2("tiling", tilingX, tilingY);
        Texture->Bind(0);
    }
    else {
        shader->SetBool("hasTexture", false);
    }

    //draw
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}


void Renderer2D::DrawLight(float x, float y, float radius, Color color, float intensity, float falloffStart) {
    lightShaderWorldSpace->use();

    lightShaderWorldSpace->SetVec3("lightColor", color.r, color.g, color.b);
    lightShaderWorldSpace->SetFloat("intensity", intensity);
    lightShaderWorldSpace->SetFloat("radius", radius);
    lightShaderWorldSpace->SetVec2("lightPos", x, y);

    float width = radius * 2;
    float height = radius * 2;

    float model[16] = {
        width,      0,     0,    0,
            0, height,     0,    0,
            0,      0,     1,    0,
            x,      y,     0,    1
    };

    lightShaderWorldSpace->SetMat4("model", model);
    lightShaderWorldSpace->SetMat4("projection", currentProjection);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Renderer2D::InitLightmap(int width, int height) {
    lightmapWidth = width;
    lightmapHeight = height;

    // Create texture (HDR format)
    glGenTextures(1, &lightmapTexture);
    glBindTexture(GL_TEXTURE_2D, lightmapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Create stencil renderbuffer
    unsigned int stencilRBO;
    glGenRenderbuffers(1, &stencilRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, stencilRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX8, width, height);

    // Create FBO
    glGenFramebuffers(1, &lightmapFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, lightmapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, lightmapTexture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, stencilRBO);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "ERROR: Lightmap framebuffer is not complete!" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    std::cout << "Lightmap initialized: " << width << "x" << height << std::endl;
}

void Renderer2D::BeginLightmapPass(Color ambientColor) {
    glBindFramebuffer(GL_FRAMEBUFFER, lightmapFBO);
    glViewport(0, 0, lightmapWidth, lightmapHeight);

    // Clear to BLACK - ambient will be added during final composite
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    // Additive blending for lights
    glBlendFunc(GL_ONE, GL_ONE);
}

void Renderer2D::EndLightmapPass() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Get window size to restore viewport
    int width, height;
    glfwGetFramebufferSize(glfwGetCurrentContext(), &width, &height);
    glViewport(0, 0, width, height);

    // Restore normal blending
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void Renderer2D::ApplyLightmap(Color ambientColor) {
    // Set multiply blending
    glBlendFunc(GL_DST_COLOR, GL_ZERO);

    lightmapApplyShader->use();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, lightmapTexture);
    lightmapApplyShader->SetInt("lightmap", 0);
    lightmapApplyShader->SetVec3("ambient", ambientColor.r, ambientColor.g, ambientColor.b);

    glBindVertexArray(fullscreenVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    // Restore normal blending
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// In Renderer2D.cpp
void Renderer2D::DrawShadowMask(const std::vector<LineSegment>& segments,
    float lightX, float lightY) {
    if (segments.empty()) return;

    // Build vertex data: for each segment, create a quad (2 triangles)
    // Vertex format: (x, y, z) where z=0 is near edge, z=1 is far edge
    std::vector<float> vertices;
    vertices.reserve(segments.size() * 6 * 3); // 6 vertices per segment, 3 floats each

    for (const auto& seg : segments) {
        float x1 = seg.x1;
        float y1 = seg.y1;
        float x2 = seg.x2;
        float y2 = seg.y2;

        // Quad as two triangles
        // Triangle 1
        vertices.push_back(x1); vertices.push_back(y1); vertices.push_back(0.0f); // near
        vertices.push_back(x2); vertices.push_back(y2); vertices.push_back(0.0f); // near
        vertices.push_back(x1); vertices.push_back(y1); vertices.push_back(1.0f); // far

        // Triangle 2
        vertices.push_back(x2); vertices.push_back(y2); vertices.push_back(0.0f); // near
        vertices.push_back(x2); vertices.push_back(y2); vertices.push_back(1.0f); // far
        vertices.push_back(x1); vertices.push_back(y1); vertices.push_back(1.0f); // far
    }

    // Upload to GPU
    glBindBuffer(GL_ARRAY_BUFFER, shadowVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

    // Draw shadow mask
    shadowShader->use();
    shadowShader->SetMat4("projection", currentProjection);
    shadowShader->SetVec2("lightPos", lightX, lightY);

    glBindVertexArray(shadowVAO);
    glDrawArrays(GL_TRIANGLES, 0, vertices.size() / 3);
    glBindVertexArray(0);
}

void Renderer2D::ClearAlphaToOne() {
    // Draw a fullscreen quad with alpha=1.0
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE); // Write to alpha only
    glBlendFunc(GL_ONE, GL_ZERO); // Overwrite

    lightmapApplyShader->use(); // Reuse existing shader
    glBindVertexArray(fullscreenVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE); // Restore
}

void Renderer2D::DrawLightWithShadows(
    float x, float y, float radius,
    Color color, float intensity, float falloffStart,
    const std::vector<LineSegment>& allShadowGeometry,
    const std::vector<ShadowCaster>& relevantCasters,
    int lightLayer)
{
    if (allShadowGeometry.empty()) {
        DrawLight(x, y, radius, color, intensity, falloffStart);
        return;
    }

    // Enable stencil test
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glClear(GL_STENCIL_BUFFER_BIT);

    // --- STEP 1: DRAW SHADOW VOLUMES ---
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    DrawShadowMask(allShadowGeometry, x, y);

    // --- STEP 2: CASTER MASKING (Only for objects on same layer or above) ---
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    for (const auto& caster : relevantCasters) {
        // Only clear stencil for objects at same layer or higher
        if (caster.layer < lightLayer) continue;  // This is the fix!

        float rad = caster.rotation * (3.14159f / 180.0f);
        float cR = cos(rad);
        float sR = sin(rad);

        float model[16] = {
            caster.width * cR,  caster.width * sR,  0, 0,
            -caster.height * sR, caster.height * cR, 0, 0,
            0, 0, 1, 0,
            caster.x, caster.y, 0, 1
        };

        shader->use();
        shader->SetMat4("model", model);
        shader->SetBool("hasTexture", false);

        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }

    // --- STEP 3: DRAW THE LIGHT ---
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilFunc(GL_EQUAL, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glStencilMask(0x00);

    DrawLight(x, y, radius, color, intensity, falloffStart);

    // Cleanup
    glDisable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
}

void Renderer2D::DrawSingleLightWithOcclusion(
    float x, float y, float radius,
    Color color, float intensity, float falloffStart,
    const std::vector<LineSegment>& segments,
    const std::vector<ShadowCaster>& casters)
{
    // If no shadows, just draw the light normally
    if (segments.empty()) {
        DrawLight(x, y, radius, color, intensity, falloffStart);
        return;
    }

    // Enable stencil test
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glClear(GL_STENCIL_BUFFER_BIT);

    // === STEP 1: Fill everything with stencil = 0 (lit) ===
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    // Draw a large quad to clear stencil to 0
    shader->use();
    shader->SetBool("hasTexture", false);
    shader->SetVec4("color", 1, 1, 1, 1);

    float bigSize = 100000.0f;
    float model[16] = {
        bigSize, 0, 0, 0,
        0, bigSize, 0, 0,
        0, 0, 1, 0,
        x, y, 0, 1
    };
    shader->SetMat4("model", model);
    shader->SetMat4("projection", currentProjection);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    // === STEP 2: Mark shadow volumes (stencil = 1) ===
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    DrawShadowMask(segments, x, y);

    // === STEP 3: Unmask caster objects (stencil = 0) ===
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    for (const auto& caster : casters) {
        float rad = caster.rotation * (3.14159f / 180.0f);
        float cR = cos(rad);
        float sR = sin(rad);

        float model[16] = {
            caster.width * cR,  caster.width * sR,  0, 0,
            -caster.height * sR, caster.height * cR, 0, 0,
            0, 0, 1, 0,
            caster.x, caster.y, 0, 1
        };

        shader->use();
        shader->SetMat4("model", model);
        shader->SetMat4("projection", currentProjection);
        shader->SetBool("hasTexture", false);
        shader->SetVec4("color", 1, 1, 1, 1);

        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    // === STEP 4: Draw light ONLY where stencil = 0 (not shadowed) ===
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilFunc(GL_EQUAL, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glStencilMask(0x00);

    DrawLight(x, y, radius, color, intensity, falloffStart);

    // Cleanup
    glDisable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
}

void Renderer2D::DrawGlowingSprite(float x, float y, float width, float height, const Color& glowColor, float glowIntensity) {
    // Draw the core (bright solid)
    shader->use();

    float model[16] = {
        width, 0, 0, 0,
        0, height, 0, 0,
        0, 0, 1, 0,
        x, y, 0, 1
    };

    shader->SetMat4("model", model);
    shader->SetMat4("projection", currentProjection);
    shader->SetBool("hasTexture", false);

    // Bright core color (boosted)
    float coreBoost = 1.5f * glowIntensity;
    shader->SetVec4("color",
        glowColor.r * coreBoost,
        glowColor.g * coreBoost,
        glowColor.b * coreBoost,
        1.0f);

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    // Draw outer glow (larger, semi-transparent)
    float glowSize = 1.8f;  // 80% larger
    float glowModel[16] = {
        width * glowSize, 0, 0, 0,
        0, height * glowSize, 0, 0,
        0, 0, 1, 0,
        x, y, 0, 1
    };

    shader->SetMat4("model", glowModel);

    // Softer, transparent glow
    shader->SetVec4("color",
        glowColor.r * glowIntensity,
        glowColor.g * glowIntensity,
        glowColor.b * glowIntensity,
        0.4f);  // Semi-transparent

    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}