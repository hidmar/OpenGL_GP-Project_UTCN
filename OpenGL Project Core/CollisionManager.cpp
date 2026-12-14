#include "CollisionManager.hpp"

#include <algorithm>
#include <cmath>

namespace gps {

    void CollisionManager::clear() {
        colliders.clear();
    }

    void CollisionManager::addCollider(const std::string& tag, const glm::vec3& minBounds, const glm::vec3& maxBounds) {
        colliders.push_back({tag, minBounds, maxBounds});
    }

    void CollisionManager::updateCollider(const std::string& tag, const glm::vec3& minBounds, const glm::vec3& maxBounds) {
        for (auto& box : colliders) {
            if (box.tag == tag) {
                box.min = minBounds;
                box.max = maxBounds;
                return;
            }
        }
        addCollider(tag, minBounds, maxBounds);
    }

    glm::vec3 CollisionManager::resolveCameraPosition(const glm::vec3& desiredPos, const Terrain& terrain,
                                                      float radius, float eyeHeight, bool walkMode) const {
        glm::vec3 pos = desiredPos;

        //valley bounds
        const float worldLimit = terrain.getHalfSize() - 12.0f;
        pos.x = glm::clamp(pos.x, -worldLimit, worldLimit);
        pos.z = glm::clamp(pos.z, -worldLimit, worldLimit);

        //resolve vertical pos first
        float testY = walkMode ? (terrain.getHeightAt(pos.x, pos.z) + eyeHeight) : pos.y;

        //push out of obstacle aabbs
        for (const auto& box : colliders) {
            if (testY < box.min.y - 0.5f || testY > box.max.y + 1.2f) {
                continue;
            }

            float closestX = glm::clamp(pos.x, box.min.x, box.max.x);
            float closestZ = glm::clamp(pos.z, box.min.z, box.max.z);

            float dx = pos.x - closestX;
            float dz = pos.z - closestZ;
            float distSq = dx * dx + dz * dz;

            if (distSq < radius * radius) {
                if (distSq > 1e-6f) {
                    float dist = std::sqrt(distSq);
                    float push = radius - dist;
                    pos.x += (dx / dist) * push;
                    pos.z += (dz / dist) * push;
                } else {
                    //push to nearest xz face
                    float toMinX = std::abs(pos.x - box.min.x);
                    float toMaxX = std::abs(box.max.x - pos.x);
                    float toMinZ = std::abs(pos.z - box.min.z);
                    float toMaxZ = std::abs(box.max.z - pos.z);
                    float m = std::min({toMinX, toMaxX, toMinZ, toMaxZ});
                    if (m == toMinX) pos.x = box.min.x - radius;
                    else if (m == toMaxX) pos.x = box.max.x + radius;
                    else if (m == toMinZ) pos.z = box.min.z - radius;
                    else pos.z = box.max.z + radius;
                }
            }
        }

        float groundY = terrain.getHeightAt(pos.x, pos.z);
        if (walkMode) {
            pos.y = groundY + eyeHeight;
        } else {
            pos.y = std::max(pos.y, groundY + 0.8f);
            pos.y = std::min(pos.y, 48.0f);
        }

        return pos;
    }
}
