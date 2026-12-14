#ifndef CollisionManager_hpp
#define CollisionManager_hpp

#include <glm/glm.hpp>
#include "Terrain.hpp"

#include <string>
#include <vector>

namespace gps {

    struct WorldBoxCollider {
        std::string tag;
        glm::vec3 min;
        glm::vec3 max;
    };

    class CollisionManager {
    public:
        void clear();
        void addCollider(const std::string& tag, const glm::vec3& minBounds, const glm::vec3& maxBounds);
        void updateCollider(const std::string& tag, const glm::vec3& minBounds, const glm::vec3& maxBounds);

        glm::vec3 resolveCameraPosition(const glm::vec3& desiredPos, const Terrain& terrain,
                                        float radius, float eyeHeight, bool walkMode) const;

    private:
        std::vector<WorldBoxCollider> colliders;
    };
}

#endif /* CollisionManager_hpp */
