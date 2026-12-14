#include "CameraTour.hpp"
#include <cmath>

namespace gps {

    void CameraTour::initDefaultVillageTour() {
        keyframes = {
            //south village overview
            { glm::vec3(1.5f, 12.5f, 22.0f), glm::vec3(0.5f, 3.0f, -4.0f) },
            //sweep toward windmill
            { glm::vec3(18.5f, 13.5f, 4.0f), glm::vec3(14.5f, 5.5f, -10.5f) },
            //pass windmill toward campfire
            { glm::vec3(13.5f, 8.5f, -20.0f), glm::vec3(0.0f, 1.5f, 0.0f) },
            //farmhouse porch and lantern
            { glm::vec3(-2.5f, 3.4f, 9.5f), glm::vec3(-10.5f, 2.4f, -1.5f) },
            //pass cart and campfire
            { glm::vec3(7.5f, 2.8f, 13.5f), glm::vec3(1.0f, 1.2f, 2.5f) },
            //pull back over mountains
            { glm::vec3(-6.5f, 11.5f, 19.5f), glm::vec3(2.0f, 3.5f, -5.0f) }
        };
    }

    void CameraTour::setActive(bool isActive) {
        this->active = isActive;
        if (isActive) {
            this->progress = 0.0f;
        }
    }

    glm::vec3 CameraTour::catmullRom(const glm::vec3& p0, const glm::vec3& p1,
                                     const glm::vec3& p2, const glm::vec3& p3, float t) {
        float t2 = t * t;
        float t3 = t2 * t;
        return 0.5f * (
            (2.0f * p1) +
            (-p0 + p2) * t +
            (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
            (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3
        );
    }

    void CameraTour::update(float dt, Camera& camera) {
        if (!active || keyframes.size() < 4) return;

        int n = static_cast<int>(keyframes.size());
        progress = std::fmod(progress + dt * speed, static_cast<float>(n));

        int i1 = static_cast<int>(std::floor(progress)) % n;
        int i0 = (i1 - 1 + n) % n;
        int i2 = (i1 + 1) % n;
        int i3 = (i1 + 2) % n;
        float t = progress - std::floor(progress);

        glm::vec3 pos = catmullRom(keyframes[i0].position, keyframes[i1].position, keyframes[i2].position, keyframes[i3].position, t);
        glm::vec3 tgt = catmullRom(keyframes[i0].target,   keyframes[i1].target,   keyframes[i2].target,   keyframes[i3].target,   t);
        camera.setView(pos, tgt);
    }
}
