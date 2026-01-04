#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Shader.h"
#include "Texture.h"
#include "Color.h"
#include <vector>

struct LineSegment {
	float x1, y1, x2, y2;
	LineSegment(float x1, float y1, float x2, float y2)
		: x1(x1), y1(y1), x2(x2), y2(y2) {
	}
};

struct ShadowCaster {
	float x, y, width, height, rotation;
	int layer;
};

class Renderer2D {
private:
	unsigned int vao = 0;
	unsigned int vbo = 0;
	unsigned int ebo = 0;

	Shader* lightShader;

	unsigned int lightmapFBO;
	unsigned int lightmapTexture;
	int lightmapWidth, lightmapHeight;

	float currentProjection[16];

	Shader* lightmapApplyShader;
	unsigned int fullscreenVAO, fullscreenVBO, fullscreenEBO;

	Shader* shadowShader;
	unsigned int shadowVAO, shadowVBO;

	Shader* lightShaderWorldSpace;
public:
	Shader* shader;

	Renderer2D();
	~Renderer2D();

	void SetProjection(float left, float right, float bottom, float top) noexcept;
	void DrawQuad(Texture* Texture, float x, float y, float width, float height, float rot, float tilingX, float tilingY, const Color& color) const noexcept;
	void DrawLight(float x, float y, float radius, Color color, float intensity, float falloffStart);

	void InitLightmap(int width, int height);
	void BeginLightmapPass(Color ambientColor);
	void EndLightmapPass();
	unsigned int GetLightmapTexture() const { return lightmapTexture; }
	void ApplyLightmap(Color ambientColor);

	void DrawShadowMask(const std::vector<LineSegment>& segments, float lightX, float lightY);
	void DrawLightWithShadows(
		float x, float y, float radius,
		Color color, float intensity, float falloffStart,
		const std::vector<LineSegment>& allShadowGeometry,
		const std::vector<ShadowCaster>& relevantCasters,
		int lightLayer
	);
	void DrawSingleLightWithOcclusion(
		float x, float y, float radius,
		Color color, float intensity, float falloffStart,
		const std::vector<LineSegment>& segments,
		const std::vector<ShadowCaster>& casters
	);
	void ClearAlphaToOne();
	void DrawGlowingSprite(float x, float y, float width, float height, const Color& glowColor, float glowIntensity);
};