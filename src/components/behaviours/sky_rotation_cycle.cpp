#include "components/behaviours/sky_rotation_cycle.h"

#include "components/frame_context.h"
#include "scene/scene.h"
#include <glm/geometric.hpp>

SkyRotationCycle::SkyRotationCycle(float duration) : _duration(duration) {}

void SkyRotationCycle::update(const FrameContext& context) {
    float days = context.scene.time.days;
    const float dayFraction =
        std::fmod(days, _duration) / _duration;  // 0 at midnight, 0.5 at noon
    const float hourAngle =
        glm::two_pi<float>() * (dayFraction - 0.5f);  // 0 at solar noon
    entity->getTransform().setRotation(
        glm::angleAxis(-hourAngle, glm::vec3(0, 1, 0)), Space::Local);
}
