#pragma once

#include "components/behaviour_base.h"
#include "components/frame_context.h"
#include "scene/entity_handle.h"

#include <glm/ext/vector_float3.hpp>
#include <optional>

struct SkyLight : BehaviourBase {
  public:
    SkyLight(float maxIntensity, float maxSkyIntensity = 0.0f,
             EntityHandle controlledSky = {});
    void start(const FrameContext& context);
    void update(const FrameContext& context);

  private:
    float _maxIntensity, _maxSkyIntensity;
    std::optional<glm::vec3> _baseAmbient;
    EntityHandle _controlledSky;
};
