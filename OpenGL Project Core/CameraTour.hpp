#ifndef CameraTour_hpp
#define CameraTour_hpp

#include <glm/glm.hpp>
#include "Camera.hpp"

#include <vector>

namespace gps {

    struct TourKeyframe {
        glm::vec3 position;
        glm::vec3 target;
    };

    class CameraTour {
    public:
        void initDefaultVillageTour();
        void setActive(bool active);
        bool isActive() const { return active; }
        void update(float dt, Camera& camera);

    private:
        std::vector<TourKeyframe> keyframes;
        bool active = false;
        float progress = 0.0f;
        float speed = 0.14f; //segments/sec

        static glm::vec3 catmullRom(const glm::vec3& p0, const glm::vec3& p1,
                                    const glm::vec3& p2, const glm::vec3& p3, float t);
    };
}

#endif /* CameraTour_hpp */
