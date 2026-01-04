#include "GameObject.h"

uint32_t GameObject::nextID = 0;

GameObject::GameObject() {
	id = ++nextID;

	this->name = "Object_" + std::to_string(id);
	this->tag = "Default";

	this->x = 200.0f;
	this->y = 100.0f;

	this->width = 20.0f;
	this->height = 20.0f;

	this->rotation = 0.0f;

	this->tilingX = 1.0f;
	this->tilingY = 1.0f;
	this->layer = 1;

	isActive = true;
	canCollide = true;
	castShadow = true;

	this->texture = nullptr;
	this->texture_path = "";
}

GameObject::GameObject(const std::string& name, const std::string tag, float x, float y, float width, float height, float rotation, float tilingX, float tilingY, int layer, Texture* texture, const std::string& texPath) {
	id = nextID;
	nextID++;


	this->name = name;
	this->tag = tag;

	this->x = x;
	this->y = y;

	this->width = width;
	this->height = height;

	this->rotation = rotation;

	this->tilingX = tilingX;
	this->tilingY = tilingY;
	this->layer = layer;

	isActive = true;
	canCollide = true;
	castShadow = true;

	this->texture = texture;
	this->texture_path = texPath;
}

GameObject::~GameObject() {
	
}

void GameObject::Render(const Renderer2D& renderer) const {
	if (!isActive) return;
	
	renderer.DrawQuad(texture, x, y, width, height, rotation, tilingX, tilingY, color);
}

void GameObject::SetPosition(float x, float y) {
	this->x = x;
	this->y = y;

	if (castShadow) {
		GenerateBoxShadow();
	}
}
void GameObject::SetSize(float width, float height) {
	this->width = width;
	this->height = height;

	if (castShadow) {
		GenerateBoxShadow();
	}
}
void GameObject::SetRotation(float rot) {
	rotation = rot;
	
	if (castShadow) {
		GenerateBoxShadow();
	}
}
void GameObject::SetTiling(float tilingX, float tilingY) {
	this->tilingX = tilingX;
	this->tilingY = tilingY;
}

void GameObject::AddShadowSegment(float x1, float y1, float x2, float y2) {
	shadowSegments.push_back(LineSegment(x1, y1, x2, y2));
}

void GameObject::ClearShadowSegments() {
	shadowSegments.clear();
}

void GameObject::GenerateBoxShadow() {
	//4 line segments around the object's bounding box
	ClearShadowSegments();

	float hw = width * 0.5f;  // half width
	float hh = height * 0.5f; // half height

	// Bottom edge (left to right)
	AddShadowSegment(x - hw, y - hh, x + hw, y - hh);
	// Right edge (bottom to top)
	AddShadowSegment(x + hw, y - hh, x + hw, y + hh);
	// Top edge (right to left)
	AddShadowSegment(x + hw, y + hh, x - hw, y + hh);
	// Left edge (top to bottom)
	AddShadowSegment(x - hw, y + hh, x - hw, y - hh);
}