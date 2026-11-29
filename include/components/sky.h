#pragma once

#include "drawables/skybox.h"

#include <glm/glm.hpp>

struct Sky {
    std::shared_ptr<const Skybox> skybox;
    float intensity = 1.0f;
    glm::vec3 tint = glm::vec3(1.0f);
    glm::vec3 ambient = glm::vec3(0.0f);
};
