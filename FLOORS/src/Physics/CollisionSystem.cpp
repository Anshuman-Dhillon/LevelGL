#include "CollisionSystem.h"

bool CollisionSystem::CheckAABB(GameObject* a, GameObject* b) {
    if (!a || !b) return false;
    if (!a->CanCollide() || !b->CanCollide()) return false;
    if (!a->IsActive() || !b->IsActive()) return false;

    float aLeft = a->GetX() - a->GetWidth() / 2.0f;
    float aRight = a->GetX() + a->GetWidth() / 2.0f;
    float aBottom = a->GetY() - a->GetHeight() / 2.0f;
    float aTop = a->GetY() + a->GetHeight() / 2.0f;

    float bLeft = b->GetX() - b->GetWidth() / 2.0f;
    float bRight = b->GetX() + b->GetWidth() / 2.0f;
    float bBottom = b->GetY() - b->GetHeight() / 2.0f;
    float bTop = b->GetY() + b->GetHeight() / 2.0f;

    // AABB collision check
    return (aLeft < bRight && aRight > bLeft &&
        aBottom < bTop && aTop > bBottom);
}

bool CollisionSystem::HandleCollision(GameObject* obj, float newX, float newY,
    const std::vector<GameObject*>& others) {
    if (!obj || !obj->CanCollide()) return false;

    // Temporarily store current position
    float oldX = obj->GetX();
    float oldY = obj->GetY();

    // Move to new position temporarily
    obj->SetPosition(newX, newY);

    // Check collision
    bool collides = false;
    for (GameObject* other : others) {
        if (other == obj) continue;  // Don't collide with self

        if (CheckAABB(obj, other)) {
            collides = true;
            break;
        }
    }

    // Restore position
    obj->SetPosition(oldX, oldY);

    return collides;
}

std::vector<GameObject*> CollisionSystem::GetOverlapping(GameObject* obj,
    const std::vector<GameObject*>& others) {
    std::vector<GameObject*> overlapping;

    for (GameObject* other : others) {
        if (other == obj) continue;

        if (CheckAABB(obj, other)) {
            overlapping.push_back(other);
        }
    }

    return overlapping;
}