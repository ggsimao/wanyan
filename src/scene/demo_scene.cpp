#include "scene/demo_scene.h"

#include "components/behaviours/camera_switcher.h"
#include "components/behaviours/flashlight.h"
#include "components/behaviours/fly_camera.h"
#include "components/behaviours/pickable.h"
#include "components/behaviours/picker.h"
#include "components/behaviours/rock_drift.h"
#include "components/behaviours/season_cycle.h"
#include "components/behaviours/sky_light.h"
#include "components/behaviours/sky_rotation_cycle.h"
#include "components/mesh_renderer.h"

#include "drawables/basic_mesh.h"
#include "drawables/model.h"
#include "drawables/skybox.h"

#include "random.h"

#include "scene/entity_handle.h"
#include "scene/layers.h"
#include "shaders/shader_program.h"

#include "textures/cube_map.h"
#include "textures/helpers.h"
#include "textures/material.h"
#include "textures/texture_2d.h"

#include <cmath>
#include <format>
#include <glm/fwd.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/trigonometric.hpp>

#include <filesystem>
#include <memory>
#include <random>
#include <utility>
#include <vector>

// The project's root directory, so assets are found whatever directory the
// program runs from. CMake defines it; without it, run from the project root.
#ifndef WANYAN_ROOT
#define WANYAN_ROOT "."
#endif

namespace {
    std::filesystem::path asset(const char* relative) {
        return std::filesystem::path(WANYAN_ROOT) / relative;
    }

    // Shaders
    constexpr const char* REGULAR_VERT_SHADER =
        "shaders/regular_vert_shader.vs";
    constexpr const char* OBJECT_FRAG_SHADER = "shaders/object_frag_shader.fs";
    constexpr const char* DEBUG_VERT_SHADER = "shaders/debug_vert_shader.vs";
    constexpr const char* DEBUG_GEO_SHADER = "shaders/debug_geo_shader.gs";
    constexpr const char* DEBUG_FRAG_SHADER = "shaders/debug_frag_shader.fs";
    constexpr const char* BUFFER_FRAG_SHADER = "shaders/buffer_frag_shader.fs";
    constexpr const char* SCREEN_VERT_SHADER =
        "shaders/screen/screen_vert_shader.vs";
    constexpr const char* RESOLVE_FRAG_SHADER =
        "shaders/screen/resolve_frag_shader.fs";
    constexpr const char* LUMINANCE_FRAG_SHADER =
        "shaders/screen/luminance_frag_shader.fs";
    constexpr const char* TONEMAP_FRAG_SHADER =
        "shaders/screen/tonemap_frag_shader.fs";
    constexpr const char* PRESENT_FRAG_SHADER =
        "shaders/screen/present_frag_shader.fs";
    constexpr const char* SKYBOX_VERT_SHADER = "shaders/skybox_vert_shader.vs";
    constexpr const char* SKYBOX_FRAG_SHADER = "shaders/skybox_frag_shader.fs";
    constexpr const char* SHADOW_VERT_SHADER = "shaders/shadow_vert_shader.vs";
    constexpr const char* SHADOW_FRAG_SHADER = "shaders/shadow_frag_shader.fs";
    constexpr const char* POINTSHADOW_LAYERED_VERT_SHADER =
        "shaders/pointshadow_layered_vert_shader.vs";
    constexpr const char* POINTSHADOW_VERT_SHADER =
        "shaders/pointshadow_vert_shader.vs";
    constexpr const char* POINTSHADOW_GEO_SHADER =
        "shaders/pointshadow_geo_shader.gs";
    constexpr const char* POINTSHADOW_FRAG_SHADER =
        "shaders/pointshadow_frag_shader.fs";

    // Textures and models
    constexpr const char* CONTAINER_TEXTURE =
        "resources/textures/container2.png";
    constexpr const char* CONTAINER_SPECULAR =
        "resources/textures/container2_specular.png";
    constexpr const char* LAMP_TEXTURE = "resources/textures/glowstone.png";
    constexpr const char* WINDOW_TEXTURE = "resources/textures/window_diff.png";
    constexpr const char* WINDOW_SPECULAR =
        "resources/textures/window_spec.png";
    constexpr const char* WOOD_TEXTURE = "resources/textures/wood_7.png";
    constexpr const char* WOOD_NORMAL_MAP =
        "resources/textures/wood_7_normal.png";
    constexpr const char* WOOD_DEPTH_MAP =
        "resources/textures/wood_7_depth.png";
    constexpr const char* ROCK_MODEL =
        "resources/models/rocks_4/GenericAsteroid.obj";
    constexpr const char* WHEATLEY_MODEL =
        "resources/models/wheatley/scene.gltf";

    constexpr float LATITUTE_DEG = 23.5f;

    // Not used yet; kept for later. Commented out because unused constants
    // are a warning, and -Werror makes that an error.
    // constexpr const char* WALL_TEXTURE = "resources/textures/wall.jpg";
    // constexpr const char* FACE_TEXTURE =
    // "resources/textures/awesomeface.png"; constexpr const char*
    // GRASS_TEXTURE = "resources/textures/grass.png"; constexpr const char*
    // ABSTRACT_CUBE = "resources/models/cube/untitled.obj"; constexpr const
    // char* BACKPACK = "resources/models/backpack/backpack.obj";

    const CubeMapPaths SKYBOX_FACES = {
        asset("resources/textures/skybox/right.jpg"),
        asset("resources/textures/skybox/left.jpg"),
        asset("resources/textures/skybox/top.jpg"),
        asset("resources/textures/skybox/bottom.jpg"),
        asset("resources/textures/skybox/front.jpg"),
        asset("resources/textures/skybox/back.jpg"),
    };

    const CubeMapPaths STARRYSKYBOX_FACES = {
        asset("resources/textures/starrysky/right.png"),
        asset("resources/textures/starrysky/left.png"),
        asset("resources/textures/starrysky/top.png"),
        asset("resources/textures/starrysky/bottom.png"),
        asset("resources/textures/starrysky/front.png"),
        asset("resources/textures/starrysky/back.png"),
    };

    TexturePtr texture(TextureType type, const char* path, GLenum wrapping) {
        return std::make_shared<const Texture2D>(type, asset(path), wrapping);
    }

    Skybox buildSkybox(const CubeMapPaths paths) {
        CubeMap cubeMap(TextureType::DIFFUSE, paths, GL_CLAMP_TO_EDGE);
        {
            CubeMapBinding binding(cubeMap);
            // Mipmapped minification relies on CubeMap::load generating the
            // mipmaps; without them this filter leaves the cube map black.
            binding.setFilters(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
        }
        return Skybox(std::move(cubeMap));
    }
}  // namespace

SceneShaders DemoShaders::forRenderer() const {
    return {object, skybox, outline, shadow, pointShadow, debug};
}

DemoShaders loadDemoShaders(const GpuFeatures& gpuFeatures) {
    PointShadowShader pointShadow =
        gpuFeatures.layeredVertexOutput
            ? PointShadowShader::layered("PointShadow",
                                         asset(POINTSHADOW_LAYERED_VERT_SHADER),
                                         asset(POINTSHADOW_FRAG_SHADER))
            : PointShadowShader::withGeometryShader(
                  "PointShadow", asset(POINTSHADOW_VERT_SHADER),
                  asset(POINTSHADOW_GEO_SHADER),
                  asset(POINTSHADOW_FRAG_SHADER));
    return {
        .object = ShaderProgram::fromFiles("Object", asset(REGULAR_VERT_SHADER),
                                           asset(OBJECT_FRAG_SHADER)),
        .debug = ShaderProgram::fromFiles("Debug", asset(DEBUG_VERT_SHADER),
                                          asset(DEBUG_GEO_SHADER),
                                          asset(DEBUG_FRAG_SHADER)),
        .outline = ShaderProgram::fromFiles(
            "Buffer", asset(REGULAR_VERT_SHADER), asset(BUFFER_FRAG_SHADER)),
        .skybox = ShaderProgram::fromFiles("Skybox", asset(SKYBOX_VERT_SHADER),
                                           asset(SKYBOX_FRAG_SHADER)),
        .shadow = ShaderProgram::fromFiles("Shadow", asset(SHADOW_VERT_SHADER),
                                           asset(SHADOW_FRAG_SHADER)),
        .screen = {.resolve = ShaderProgram::fromFiles(
                       "Resolve", asset(SCREEN_VERT_SHADER),
                       asset(RESOLVE_FRAG_SHADER)),
                   .luminance = ShaderProgram::fromFiles(
                       "Luminance", asset(SCREEN_VERT_SHADER),
                       asset(LUMINANCE_FRAG_SHADER)),
                   .tonemap = ShaderProgram::fromFiles(
                       "Tone mapping", asset(SCREEN_VERT_SHADER),
                       asset(TONEMAP_FRAG_SHADER)),
                   .present = ShaderProgram::fromFiles(
                       "Present", asset(SCREEN_VERT_SHADER),
                       asset(PRESENT_FRAG_SHADER))},
        .pointShadow = std::move(pointShadow),
    };
}

std::vector<EntityHandle> buildDemoScene(Scene& scene) {
    scene.time = Time(48000, 8);

    std::vector<EntityHandle> entities;

    /// Light

    const glm::vec3 white(1.0f);
    const Attenuation pointAttenuation{
        .constant = 1.0f, .linear = 0.5f, .quadratic = 0.25f};
    const Attenuation flashlightAttenuation{
        .constant = 1.0f, .linear = 0.09f, .quadratic = 0.032f};

    /// Camera

    glm::vec3 cameraPos = {0.0f, 0.0f, -2.0f};

    Model wheatley_model = Model(asset(WHEATLEY_MODEL));

    Light flashlight =
        Light{.color = white,
              .intensity = 2.5f,
              .on = false,
              .kind = Spotlight{.attenuation = flashlightAttenuation,
                                .innerCutoff = glm::radians(15.0f),
                                .outerCutoff = glm::radians(20.0f)},
              .castsShadows = true};

    auto camera = scene.create(
        {.name = "Camera",
         .pos = cameraPos,
         .rot = glm::quatLookAt(glm::normalize(-cameraPos),
                                glm::vec3(0.0f, 1.0f, 0.0f)),
         .camera = Camera{.mask = layers::ALL & ~layers::PLAYER_1},
         .light = flashlight,
         .behaviours = {FlyCamera{}, Flashlight{}, Picker{}, Pickable(0.15f)}});
    auto mirror_camera = scene.create({
        .name = "Mirror camera",
        .parent = camera,
        .rot = glm::quat(0.0f, 0.0f, 1.0f, 0.0f),
        .camera = Camera{.mask = layers::ALL & ~layers::PLAYER_1},
    });
    auto player1 = scene.create({
        .name = "Camera model",
        .parent = camera,
        .rot = glm::quat(0.7071068f, 0.0f, 0.7071068f, 0.0f),
        .scale = glm::vec3(0.01),
        .meshRenderer = MeshRenderer{.parts = {wheatley_model.meshes()},
                                     .layer = layers::PLAYER_1},
    });

    entities.push_back(camera);
    entities.push_back(mirror_camera);
    entities.push_back(player1);
    if (auto flashlight = scene.get(camera)->getLight()) {
        flashlight->fixture = player1;
    }

    scene.setActiveCamera(camera);

    glm::vec3 camera2Pos = {2.0f, 0.0f, 0.0f};

    auto camera2 = scene.create(
        {.name = "Camera 2",
         .pos = camera2Pos,
         .rot = glm::quatLookAt(glm::normalize(-camera2Pos),
                                glm::vec3(0.0f, 1.0f, 0.0f)),
         .camera = Camera{.mask = layers::ALL & ~layers::PLAYER_2},
         .light = flashlight,
         .behaviours = {FlyCamera{}, Flashlight{}, Picker{}, Pickable(0.15f)}});
    auto player2 = scene.create({
        .name = "Camera 2 model",
        .parent = camera2,
        .rot = glm::quat(0.7071068f, 0.0f, 0.7071068f, 0.0f),
        .scale = glm::vec3(0.01),
        .meshRenderer = MeshRenderer{.parts = {wheatley_model.meshes()},
                                     .layer = layers::PLAYER_2},
    });

    entities.push_back((camera2));
    entities.push_back(player2);
    if (auto flashlight = scene.get(camera2)->getLight()) {
        flashlight->fixture = player2;
    }

    scene.get(camera)->addBehaviour<CameraSwitcher>(
        std::vector<EntityHandle>({camera, camera2}));
    scene.get(camera2)->addBehaviour<CameraSwitcher>(
        std::vector<EntityHandle>({camera, camera2}));

    /// Sun

    EntityHandle baseSky =
        scene.create({.name = "Base sky",
                      .sky = Sky{.skybox = std::make_shared<const Skybox>(
                                     buildSkybox(SKYBOX_FACES)),
                                 .intensity = 10.0f,
                                 .tint = {1.0f, 1.0f, 1.0f},
                                 .ambient = {0.02, 0.02, 0.02}}});

    entities.push_back(baseSky);

    EntityHandle skyPivot = scene.create({.name = "Sky pivot"});
    scene.get(skyPivot)->getTransform().setRotation(
        glm::angleAxis(glm::radians(LATITUTE_DEG) - glm::half_pi<float>(),
                       glm::vec3(1, 0, 0)),
        Space::Local);
    EntityHandle hour =
        scene.create({.name = "Hour",
                      .parent = skyPivot,
                      .sky = Sky{.skybox = std::make_shared<const Skybox>(
                                     buildSkybox(STARRYSKYBOX_FACES)),
                                 .intensity = 0.05f,
                                 .tint = {1.0f, 1.0f, 1.0f},
                                 .ambient = {0.01, 0.01, 0.01}},
                      .behaviours = {SkyRotationCycle(1.0f)}});
    EntityHandle season = scene.create(
        {.name = "Season", .parent = hour, .behaviours = {SeasonCycle()}});
    EntityHandle sun =
        scene.create({.name = "Sun",
                      .parent = season,
                      .pos = glm::vec3(0.0f),
                      .light = Light{.color = white,
                                     .intensity = 0.0f,
                                     .on = true,
                                     .kind = DirectionalLight{},
                                     .castsShadows = true},
                      .behaviours = {SkyLight(50.0f, 10.0f, baseSky)}});

    entities.push_back(skyPivot);
    entities.push_back(hour);
    entities.push_back(season);
    entities.push_back(sun);

    /// Box

    const auto cube = BasicMesh::cube(1.0f, Material({}));
    auto cubeBuffers = cube.buffers();
    Material boxMaterial(
        {.diff = {texture(TextureType::DIFFUSE, CONTAINER_TEXTURE,
                          GL_CLAMP_TO_EDGE)},
         .spec = {texture(TextureType::SPECULAR, CONTAINER_SPECULAR,
                          GL_CLAMP_TO_EDGE)},
         .shininess = 8.0f});
    auto boxMesh = std::make_shared<const BasicMesh>(cubeBuffers, boxMaterial);

    entities.push_back(scene.create(
        {.name = "Box",
         .meshRenderer =
             MeshRenderer{.parts = {boxMesh},
                          .outline = Outline{.color = {0.5f, 0.2f, 0.3f}}},
         .behaviours = {Spin{}, Pickable(0.5f)}}));

    /// Lamps

    Material lampMaterial({.diff = {texture(TextureType::DIFFUSE, LAMP_TEXTURE,
                                            GL_CLAMP_TO_EDGE)},
                           .shininess = 32.0f});
    auto lampMesh =
        std::make_shared<const BasicMesh>(cubeBuffers, lampMaterial);
    PointLight lampLight = PointLight{.attenuation = pointAttenuation};

    auto lampLightColor = Light{.color = white,
                                .intensity = 1.0f,
                                .on = true,
                                .kind = lampLight,
                                .castsShadows = true};

    entities.push_back(scene.create({
        .name = "Lamp 1",
        .pos = glm::vec3(0.0f, 2.0f, 0.0f),
        .scale = glm::vec3(0.1f),
        .meshRenderer = MeshRenderer{.parts = {lampMesh}},
        .light = lampLightColor,
        .behaviours = {Pickable(0.05f)},
    }));
    entities.push_back(scene.create({
        .name = "Lamp 2",
        .pos = glm::vec3(-1.0f, -2.0f, -1.0f),
        .scale = glm::vec3(0.1f),
        .meshRenderer = MeshRenderer{.parts = {lampMesh}},
        .light = lampLightColor,
        .behaviours = {Pickable(0.05f)},
    }));
    // entities.push_back(scene.create({
    //     .name = "Lamp 3",
    //     .pos = glm::vec3(1.0f, 0.0f, 1.0f),
    //     .scale = glm::vec3(0.1f),
    //     .meshRenderer = MeshRenderer{.parts = {lampMesh}},
    //     .light = lampLightColor,
    //     .behaviours = {Pickable(0.05f)},
    // }));
    // entities.push_back(scene.create({
    //     .name = "Lamp 4",
    //     .pos = glm::vec3(0.0f, 2.0f, -2.5f),
    //     .scale = glm::vec3(0.1f),
    //     .meshRenderer = MeshRenderer{.parts = {lampMesh}},
    //     .light = lampLightColor,
    //     .behaviours = {Pickable(0.05f)},
    // }));

    /// Rocks

    std::uniform_int_distribution<unsigned> rate(0, 1000);
    auto rockModel = Model(asset(ROCK_MODEL));
    for (std::size_t i = 0; i < ROCK_INSTANCES; ++i) {
        const unsigned angularRate = rate(random_engine::engine());
        const unsigned linearRate = rate(random_engine::engine());
        entities.push_back(scene.create(
            {.name = std::format("Rock {}", i),
             .pos = glm::vec3{randomIn({.min = -10.0, .max = 10.0}),
                              randomIn({.min = -10.0, .max = 10.0}),
                              randomIn({.min = -10.0, .max = 10.0})},
             .scale = glm::vec3(0.1f),
             .meshRenderer = MeshRenderer{.parts = rockModel.meshes()},
             .behaviours = {RockDrift(0.1f, 0.01f, angularRate, linearRate),
                            Pickable(0.075f)}}));
    }

    /// Window

    entities.push_back(scene.create(
        {.name = "Window",
         .pos = {0.0f, 1.5f, -1.5f},
         .meshRenderer =
             MeshRenderer{.parts = {std::make_shared<const BasicMesh>(
                              BasicMesh::square(
                                  1.0f, Material({.diff = {texture(
                                                      TextureType::DIFFUSE,
                                                      WINDOW_TEXTURE,
                                                      GL_CLAMP_TO_EDGE)},
                                                  .spec = {texture(
                                                      TextureType::SPECULAR, WINDOW_SPECULAR, GL_CLAMP_TO_EDGE)},
                                                  .shininess = 8.0f,
                                                  .transparent = true})))}},
         .behaviours = {Pickable(0.5f)}}));

    /// Floor

    entities.push_back(scene.create(
        {.name = "Floor",
         .pos = {0.0f, -1.5f, 0.0f},
         .rot = {0.7071068f, -0.7071068f, 0.0f, 0.0f},
         .meshRenderer = MeshRenderer{
             .parts = {std::make_shared<const BasicMesh>(BasicMesh::square(
                 10.0f, Material({
                            .diff = {texture(TextureType::DIFFUSE, WOOD_TEXTURE,
                                             GL_REPEAT)},
                            .normalMap = texture(TextureType::NORMAL,
                                                 WOOD_NORMAL_MAP, GL_REPEAT),
                            .depthMap = texture(TextureType::DEPTH,
                                                WOOD_DEPTH_MAP, GL_REPEAT),
                            .shininess = 16.0f,
                            .heightScale = 0.02f,
                            .clipParallaxEdges = true,
                        })))}}}));

    return entities;
}
