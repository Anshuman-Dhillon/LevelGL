#pragma once
#include "../Gameplay/GameObject.h"
#include <vector>

class CollisionSystem {
public:
    // Check if two AABBs overlap
    static bool CheckAABB(GameObject* a, GameObject* b);

    // Check if object at (x, y) would collide with any collidable objects
    static bool HandleCollision(GameObject* obj, float newX, float newY, const std::vector<GameObject*>& others);

    // Get all objects that overlap with given object
    static std::vector<GameObject*> GetOverlapping(GameObject* obj, const std::vector<GameObject*>& others);
};