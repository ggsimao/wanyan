#include "components/behaviours/sky_light.h"

#include "components/frame_context.h"
#include "components/sky.h"
#include "scene/scene.h"
#include <glm/geometric.hpp>
#include <optional>

SkyLight::SkyLight(float maxIntensity, float maxSkyIntensity,
                   EntityHandle controlledSky)
    : _maxIntensity(maxIntensity), _maxSkyIntensity(maxSkyIntensity),
      _controlledSky(controlledSky) {}

void SkyLight::start(const FrameContext& context) {
    if (Entity* sky = context.scene.get(_controlledSky); sky) {
        if (Sky* component = sky->getSky()) {
            _baseAmbient = component->ambient;
        }
    }
}

void SkyLight::update(const FrameContext& context) {
    if (auto light = entity->getLight()) {
        const glm::vec3 direction = glm::normalize(
            entity->getTransform().getRot() * glm::vec3(0.0f, 0.0f, -1.0f));
        const float elevation = -direction.y;
        const float visible = glm::smoothstep(
            -0.05f, 0.1f, elevation);  // 0 below the horizon, 1 a bit above it
        float intensity = _maxIntensity * visible;

        light->on = intensity > 0.0f;

        const float daylight = std::max(elevation, 0.0f);  // ~sin(altitude)
        const float zenithDeg = 90.0f - glm::degrees(std::asin(daylight));
        const float airMass =
            1.0f /
            (daylight + 0.50572f * std::pow(96.07995f - zenithDeg, -1.6364f));
        const glm::vec3 scatter =
            0.1f * glm::vec3(0.43f, 1.0f, 2.45f);  // (550 nm / λ)^4 for R, G, B
        const glm::vec3 transmittance = glm::exp(-scatter * airMass);
        const glm::vec3 color =
            transmittance / glm::exp(-scatter);  // normalised so noon is white
        light->color = color;
        light->intensity = intensity;
        if (Entity* sky = context.scene.get(_controlledSky)) {
            if (Sky* component = sky->getSky()) {
                const float twilight =
                    0.05f * glm::smoothstep(-0.1f, 0.0f, elevation);
                const float skyLevel = twilight + daylight;
                component->intensity = _maxSkyIntensity * skyLevel;
                component->ambient =
                    _baseAmbient.value_or(glm::vec3(0.0f)) * skyLevel;
                component->tint = color;
            }
        }
    }
}
