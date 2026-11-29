#pragma once

#include "components/behaviour_base.h"
#include "components/frame_context.h"

#include <glm/ext/vector_float3.hpp>

struct SkyRotationCycle : BehaviourBase {
  public:
    SkyRotationCycle(float duration);
    void update(const FrameContext& context);

  private:
    float _duration;
};
