#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #ifndef GL_SILENCE_DEPRECATION
        #define GL_SILENCE_DEPRECATION
    #endif
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"
#include "Terrain.hpp"
#include "Skybox.hpp"
#include "ParticleSystem.hpp"
#include "CollisionManager.hpp"
#include "CameraTour.hpp"
#include "HelpOverlay.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

//window and shadow fbo
gps::Window myWindow;
const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
GLuint shadowMapFBO = 0;
GLuint depthMapTexture = 0;

//camera and input
gps::Camera myCamera(
    glm::vec3(1.5f, 5.5f, 23.0f),
    glm::vec3(0.0f, 2.0f, -2.0f),
    glm::vec3(0.0f, 1.0f, 0.0f)
);
bool pressedKeys[1024]{};
bool firstMouse = true;
double lastMouseX = 640.0;
double lastMouseY = 400.0;
bool cursorCaptured = true;

//scene state
enum class ViewMode {
    SOLID = 1,
    WIREFRAME = 2,
    POLYGONAL = 3,
    SMOOTH = 4
};

ViewMode currentViewMode = ViewMode::SOLID;
bool walkMode = false;
bool flashlightOn = true;
bool autoDayNight = false;
float nightFactor = 0.05f; //dusk to night
bool enableFog = true;
bool enableSnow = true;
bool enableWind = true;
bool showHelpOverlay = false;
float helpOverlayAlpha = 0.0f;

//animation state
float simTime = 0.0f;
float windmillAngle = 0.0f;
float lanternSwingAngle = 0.0f;
glm::vec3 lanternLightPosWorld(0.0f);
glm::vec3 campfirePosWorld(0.0f);

//cart state
const glm::vec3 CART_DEFAULT_POS(4.2f, 0.0f, 7.0f);
const float CART_DEFAULT_YAW = 148.0f;
const float CART_DEFAULT_SCALE = 2.6f;

glm::vec3 cartPos = CART_DEFAULT_POS;
float cartYawDeg = CART_DEFAULT_YAW;
float cartScale = CART_DEFAULT_SCALE;
float cartWheelAngle = 0.0f;

//projection
glm::mat4 projection(1.0f);

//shaders
gps::Shader basicShader;
gps::Shader terrainShader;
gps::Shader depthMapShader;
gps::Shader skyboxShader;
gps::Shader particleShader;
gps::Shader hudShader;

//subsystems
gps::Terrain terrain;
gps::Skybox skybox;
gps::ParticleSystem particles;
gps::CollisionManager collisionManager;
gps::CameraTour cameraTour;
gps::HelpOverlay helpOverlay;

//models
gps::Model3D farmhouseModel;
gps::Model3D crateModel;
gps::Model3D windmillRotorModel;
gps::Model3D wallBlockModel;
gps::Model3D wallWoodBlockModel;
gps::Model3D wallDoorModel;
gps::Model3D wallWindowModel;
gps::Model3D roofHighPointModel;
gps::Model3D bannerRedModel;
gps::Model3D cartBodyModel;
gps::Model3D wheelModel;
gps::Model3D streetLanternModel;
gps::Model3D hangingLanternCandleModel;
gps::Model3D hangingLanternGlassModel;
gps::Model3D pillarWoodModel;
gps::Model3D campfireStonesModel;
gps::Model3D campfireLogsModel;
gps::Model3D stumpModel;
gps::Model3D benchModel;
gps::Model3D barrelModel;
gps::Model3D tentModel;
gps::Model3D stallGreenModel;
gps::Model3D fenceModel;
gps::Model3D fenceGateModel;
gps::Model3D logStackModel;
gps::Model3D pineTallA, pineTallB, pineTallC, pineDefaultA;
gps::Model3D rockLargeA, rockLargeB, rockSmallA;

struct StaticProp {
    const gps::Model3D* model;
    glm::vec3 pos;
    float yawDeg;
    float scale;
    bool windSway;
    bool addCollider;
    float colliderScaleXZ;
};
std::vector<StaticProp> villageProps;

//windmill transform
const glm::vec3 WINDMILL_POS(15.5f, 0.0f, -11.0f);
const float WINDMILL_YAW = -132.0f;
const float WINDMILL_SCALE = 3.0f;

//farmhouse transform
const glm::vec3 FARMHOUSE_POS(-14.5f, 0.0f, -3.0f);
const float FARMHOUSE_YAW = 78.0f;
const float FARMHOUSE_SCALE = 0.36f;

//lantern post transform
const glm::vec3 LANTERN_POST_POS(-5.2f, 0.0f, 1.8f);
const float LANTERN_POST_YAW = 22.0f;

//gl error checker
GLenum glCheckError_(const char* file, int line) {
    GLenum errorCode;
    GLenum lastError = GL_NO_ERROR;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        lastError = errorCode;
        std::string error;
        switch (errorCode) {
            case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
            case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
            case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
            case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
            default:                               error = "UNKNOWN_ERROR"; break;
        }
        std::cerr << "[GL ERROR] " << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return lastError;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void updateProjection(int fbWidth, int fbHeight) {
    float aspect = (fbHeight > 0) ? (static_cast<float>(fbWidth) / static_cast<float>(fbHeight)) : (16.0f / 9.0f);
    projection = glm::perspective(glm::radians(48.0f), aspect, 0.15f, 260.0f);
}

void windowResizeCallback(GLFWwindow* window, int width, int height) {
    (void)window;
    (void)width;
    (void)height;
    myWindow.refreshFramebufferSize();
    int fbW = myWindow.getFramebufferWidth();
    int fbH = myWindow.getFramebufferHeight();
    glViewport(0, 0, fbW, fbH);
    updateProjection(fbW, fbH);
}


void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
    (void)scancode;
    (void)mode;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;

            switch (key) {
                case GLFW_KEY_1: currentViewMode = ViewMode::SOLID;     break;
                case GLFW_KEY_2: currentViewMode = ViewMode::WIREFRAME; break;
                case GLFW_KEY_3: currentViewMode = ViewMode::POLYGONAL; break;
                case GLFW_KEY_4: currentViewMode = ViewMode::SMOOTH;    break;
                case GLFW_KEY_C:
                    walkMode = !walkMode;
                    std::cout << "[Mode] " << (walkMode ? "Grounded Walk + Collision" : "Free-Fly") << std::endl;
                    break;
                case GLFW_KEY_F:
                    flashlightOn = !flashlightOn;
                    std::cout << "[Flashlight] " << (flashlightOn ? "ON" : "OFF") << std::endl;
                    break;
                case GLFW_KEY_N:
                    autoDayNight = !autoDayNight;
                    std::cout << "[Day/Night Cycle] " << (autoDayNight ? "AUTO" : "MANUAL") << std::endl;
                    break;
                case GLFW_KEY_G:
                    enableFog = !enableFog;
                    std::cout << "[Fog] " << (enableFog ? "ON" : "OFF") << std::endl;
                    break;
                case GLFW_KEY_P:
                    enableSnow = !enableSnow;
                    std::cout << "[Snow] " << (enableSnow ? "ON" : "OFF") << std::endl;
                    break;
                case GLFW_KEY_V:
                    enableWind = !enableWind;
                    std::cout << "[Wind] " << (enableWind ? "ON" : "OFF") << std::endl;
                    break;
                case GLFW_KEY_H:
                    showHelpOverlay = !showHelpOverlay;
                    std::cout << "[Help Tab] " << (showHelpOverlay ? "SHOWN" : "HIDDEN") << std::endl;
                    break;
                case GLFW_KEY_T:
                    cameraTour.setActive(!cameraTour.isActive());
                    std::cout << "[Camera Tour] " << (cameraTour.isActive() ? "STARTED" : "STOPPED") << std::endl;
                    break;
                case GLFW_KEY_R:
                    cartPos = CART_DEFAULT_POS;
                    cartPos.y = terrain.getHeightAt(cartPos.x, cartPos.z);
                    cartYawDeg = CART_DEFAULT_YAW;
                    cartScale = CART_DEFAULT_SCALE;
                    cartWheelAngle = 0.0f;
                    break;
                case GLFW_KEY_TAB:
                    cursorCaptured = !cursorCaptured;
                    glfwSetInputMode(window, GLFW_CURSOR, cursorCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
                    firstMouse = true;
                    break;
                default:
                    break;
            }
        } else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    (void)window;
    if (!cursorCaptured || cameraTour.isActive()) {
        lastMouseX = xpos;
        lastMouseY = ypos;
        return;
    }

    if (firstMouse) {
        lastMouseX = xpos;
        lastMouseY = ypos;
        firstMouse = false;
        return;
    }

    double xoffset = xpos - lastMouseX;
    double yoffset = lastMouseY - ypos;
    lastMouseX = xpos;
    lastMouseY = ypos;

    const float sensitivity = 0.11f;
    myCamera.rotate(static_cast<float>(yoffset) * sensitivity, static_cast<float>(xoffset) * sensitivity);
}

glm::mat4 buildCartMatrix() {
    float groundY = terrain.getHeightAt(cartPos.x, cartPos.z);
    glm::mat4 M(1.0f);
    M = glm::translate(M, glm::vec3(cartPos.x, groundY, cartPos.z));
    M = glm::rotate(M, glm::radians(cartYawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    M = glm::scale(M, glm::vec3(cartScale));
    return M;
}

void updateCartCollider() {
    const float hx = 0.44f * cartScale;
    const float hz = 0.68f * cartScale;
    float c = std::abs(std::cos(glm::radians(cartYawDeg)));
    float s = std::abs(std::sin(glm::radians(cartYawDeg)));
    float halfX = hx * c + hz * s;
    float halfZ = hx * s + hz * c;
    float groundY = terrain.getHeightAt(cartPos.x, cartPos.z);
    collisionManager.updateCollider(
        "cart",
        glm::vec3(cartPos.x - halfX, groundY, cartPos.z - halfZ),
        glm::vec3(cartPos.x + halfX, groundY + 0.65f * cartScale, cartPos.z + halfZ)
    );
}

void addModelWorldCollider(const std::string& tag, const gps::Model3D& mdl, const glm::vec3& pos,
                           float yawDeg, float scale, float shrinkXZ = 0.85f, float yOffset = 0.0f) {
    gps::AABB aabb = mdl.getLocalAABB();
    glm::vec3 center((aabb.min.x + aabb.max.x) * 0.5f, 0.0f, (aabb.min.z + aabb.max.z) * 0.5f);
    float hx = (aabb.max.x - aabb.min.x) * 0.5f * shrinkXZ;
    float hz = (aabb.max.z - aabb.min.z) * 0.5f * shrinkXZ;

    glm::mat4 rot = glm::rotate(glm::mat4(1.0f), glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::vec2 corners[4] = {
        {center.x - hx, center.z - hz},
        {center.x + hx, center.z - hz},
        {center.x - hx, center.z + hz},
        {center.x + hx, center.z + hz}
    };

    float minX = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    float minZ = std::numeric_limits<float>::max();
    float maxZ = std::numeric_limits<float>::lowest();
    for (const auto& c2 : corners) {
        glm::vec4 r = rot * glm::vec4(c2.x * scale, 0.0f, c2.y * scale, 1.0f);
        minX = std::min(minX, pos.x + r.x);
        maxX = std::max(maxX, pos.x + r.x);
        minZ = std::min(minZ, pos.z + r.z);
        maxZ = std::max(maxZ, pos.z + r.z);
    }

    glm::vec3 wMin(minX, pos.y + (aabb.min.y + yOffset) * scale, minZ);
    glm::vec3 wMax(maxX, pos.y + (aabb.max.y + yOffset) * scale, maxZ);
    collisionManager.addCollider(tag, wMin, wMax);
}

void initShadowMap() {
    glGenFramebuffers(1, &shadowMapFBO);
    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        throw std::runtime_error("Shadow map FBO incomplete!");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void initScene() {
    terrain.generate(180.0f, 145, 1337);
    terrain.loadTextures(
        "assets/textures/terrain/Moss002_1K-JPG_Color.jpg",
        "assets/textures/terrain/Moss002_1K-JPG_NormalGL.jpg",
        "assets/textures/terrain/Snow014_1K-JPG_Color.jpg",
        "assets/textures/terrain/Snow014_1K-JPG_NormalGL.jpg",
        "assets/textures/terrain/PavingStones119_1K-JPG_Color.jpg",
        "assets/textures/terrain/PavingStones119_1K-JPG_NormalGL.jpg"
    );

    skybox.loadCubemaps("assets/textures/skybox/dusk", "assets/textures/skybox/night");
    particles.init(1500, 110, 40);
    cameraTour.initDefaultVillageTour();
    helpOverlay.init("assets/textures/ui/help_overlay.png");

    //load models
    farmhouseModel.LoadModel("assets/models/farmhouse/Farmhouse.obj");
    crateModel.LoadModel("assets/models/crate/crate.obj");

    windmillRotorModel.LoadModel("assets/models/fantasy_town/windmill.obj");
    wallBlockModel.LoadModel("assets/models/fantasy_town/wall-block.obj");
    wallWoodBlockModel.LoadModel("assets/models/fantasy_town/wall-wood-block.obj");
    wallDoorModel.LoadModel("assets/models/fantasy_town/wall-door.obj");
    wallWindowModel.LoadModel("assets/models/fantasy_town/wall-window-glass.obj");
    roofHighPointModel.LoadModel("assets/models/fantasy_town/roof-high-point.obj");
    bannerRedModel.LoadModel("assets/models/fantasy_town/banner-red.obj");

    //skip static cart wheels
    cartBodyModel.LoadModel("assets/models/fantasy_town/cart.obj", "Group");
    wheelModel.LoadModel("assets/models/fantasy_town/wheel.obj");

    streetLanternModel.LoadModel("assets/models/fantasy_town/lantern.obj");
    hangingLanternCandleModel.LoadModel("assets/models/graveyard/lantern-candle.obj");
    hangingLanternGlassModel.LoadModel("assets/models/graveyard/lantern-glass.obj");
    pillarWoodModel.LoadModel("assets/models/fantasy_town/pillar-wood.obj");

    campfireStonesModel.LoadModel("assets/models/nature/campfire_stones.obj");
    campfireLogsModel.LoadModel("assets/models/nature/campfire_logs.obj");
    stumpModel.LoadModel("assets/models/nature/stump_roundDetailed.obj");
    benchModel.LoadModel("assets/models/graveyard/bench.obj");

    barrelModel.LoadModel("assets/models/survival/barrel.obj");
    tentModel.LoadModel("assets/models/survival/tent.obj");
    stallGreenModel.LoadModel("assets/models/fantasy_town/stall-green.obj");
    fenceModel.LoadModel("assets/models/fantasy_town/fence.obj");
    fenceGateModel.LoadModel("assets/models/fantasy_town/fence-gate.obj");
    logStackModel.LoadModel("assets/models/nature/log_stackLarge.obj");

    pineTallA.LoadModel("assets/models/nature/tree_pineTallA.obj");
    pineTallB.LoadModel("assets/models/nature/tree_pineTallB.obj");
    pineTallC.LoadModel("assets/models/nature/tree_pineTallC.obj");
    pineDefaultA.LoadModel("assets/models/nature/tree_pineDefaultA.obj");

    rockLargeA.LoadModel("assets/models/nature/rock_largeA.obj");
    rockLargeB.LoadModel("assets/models/nature/rock_largeB.obj");
    rockSmallA.LoadModel("assets/models/nature/rock_smallA.obj");

    //village props and colliders
    collisionManager.clear();

    //campfire area
    float cfY = terrain.getHeightAt(0.0f, 0.0f);
    campfirePosWorld = glm::vec3(0.0f, cfY + 0.35f, 0.0f);
    villageProps.push_back({&campfireStonesModel, {0.0f, cfY, 0.0f}, 0.0f, 2.9f, false, true, 0.9f});
    villageProps.push_back({&campfireLogsModel,   {0.0f, cfY + 0.02f, 0.0f}, 24.0f, 2.8f, false, false, 1.0f});
    villageProps.push_back({&stumpModel,          {-2.2f, terrain.getHeightAt(-2.2f, 1.4f), 1.4f}, 25.0f, 2.4f, false, true, 0.9f});
    villageProps.push_back({&stumpModel,          { 2.1f, terrain.getHeightAt( 2.1f, -1.6f), -1.6f}, -40.0f, 2.5f, false, true, 0.9f});
    villageProps.push_back({&stumpModel,          {-1.6f, terrain.getHeightAt(-1.6f, -2.1f), -2.1f}, 80.0f, 2.3f, false, true, 0.9f});
    villageProps.push_back({&benchModel,          { 2.4f, terrain.getHeightAt( 2.4f, 1.5f), 1.5f}, -128.0f, 2.5f, false, true, 0.9f});

    //farmhouse collider
    float fhY = terrain.getHeightAt(FARMHOUSE_POS.x, FARMHOUSE_POS.z);
    addModelWorldCollider("farmhouse", farmhouseModel, glm::vec3(FARMHOUSE_POS.x, fhY, FARMHOUSE_POS.z), FARMHOUSE_YAW, FARMHOUSE_SCALE, 0.90f, -0.084f);

    //windmill collider
    float wmY = terrain.getHeightAt(WINDMILL_POS.x, WINDMILL_POS.z);
    collisionManager.addCollider(
        "windmill",
        glm::vec3(WINDMILL_POS.x - 1.75f, wmY, WINDMILL_POS.z - 1.75f),
        glm::vec3(WINDMILL_POS.x + 1.75f, wmY + 12.0f, WINDMILL_POS.z + 1.75f)
    );

    //crates
    auto addCrate = [&](float x, float z, float yaw, float s) {
        float y = terrain.getHeightAt(x, z) + s; //offset crate base
        villageProps.push_back({&crateModel, {x, y, z}, yaw, s, false, false, 1.0f});
        collisionManager.addCollider("crate", {x - s, y - s, z - s}, {x + s, y + s, z + s});
    };
    addCrate(-9.2f, 5.2f, 14.0f, 0.62f);
    addCrate(-7.9f, 5.6f, -18.0f, 0.56f);
    addCrate( 5.4f, -10.8f, 32.0f, 0.58f);

    //props
    auto addGrounded = [&](const gps::Model3D* m, float x, float z, float yaw, float s, bool sway, bool coll) {
        float y = terrain.getHeightAt(x, z);
        villageProps.push_back({m, {x, y, z}, yaw, s, sway, coll, 0.85f});
        if (coll) {
            addModelWorldCollider("prop", *m, {x, y, z}, yaw, s, 0.85f);
        }
    };

    addGrounded(&barrelModel,       -8.6f,  3.8f,  15.0f, 2.8f, false, true);
    addGrounded(&barrelModel,       -9.4f,  3.5f,  60.0f, 2.8f, false, true);
    addGrounded(&logStackModel,     -9.8f, -8.5f,  82.0f, 3.0f, false, true);
    addGrounded(&stallGreenModel,    6.2f, -12.2f, -22.0f, 3.1f, false, true);
    addGrounded(&tentModel,         -11.0f, 10.5f, 142.0f, 4.8f, false, true);
    addGrounded(&streetLanternModel, 8.6f,  1.4f,  0.0f,  2.6f, false, true);
    addGrounded(&streetLanternModel, 11.4f, -4.6f, 35.0f, 2.6f, false, true);
    addGrounded(&streetLanternModel, -4.5f, 11.2f, -20.0f, 2.6f, false, true);

    //fences
    addGrounded(&fenceModel,     -7.2f,  7.5f,  90.0f, 2.6f, false, true);
    addGrounded(&fenceModel,     -4.6f,  7.5f,  90.0f, 2.6f, false, true);
    addGrounded(&fenceGateModel, -11.5f, 7.5f,  90.0f, 2.6f, false, false);

    //pine trees
    struct TreeSpec { float x, z, s, yaw; int type; };
    const TreeSpec trees[] = {
        {-24.0f, -18.0f, 4.8f,  15.0f, 0}, {-28.0f, -10.0f, 5.4f,  72.0f, 1},
        {-26.5f,   4.0f, 4.4f, 130.0f, 2}, {-23.0f,  14.0f, 5.1f, 210.0f, 3},
        {-18.0f,  22.0f, 4.6f,  45.0f, 0}, {-10.0f,  25.0f, 5.5f, 188.0f, 1},
        {  9.0f,  23.0f, 4.9f,  95.0f, 2}, { 18.0f,  19.0f, 5.8f, 305.0f, 1},
        { 24.0f,  10.0f, 4.5f,  12.0f, 3}, { 27.5f,  -2.0f, 5.3f, 165.0f, 0},
        { 28.0f, -16.0f, 5.9f, 250.0f, 1}, { 22.0f, -25.0f, 4.7f,  40.0f, 2},
        { 11.0f, -28.0f, 5.6f, 115.0f, 0}, {  0.0f, -29.0f, 6.2f, 200.0f, 1},
        {-12.0f, -26.0f, 5.0f,  60.0f, 3}, {-20.0f, -24.0f, 5.7f, 140.0f, 2},
        {-34.0f, -22.0f, 6.1f,  33.0f, 1}, {-36.0f,  -4.0f, 5.8f, 275.0f, 0},
        {-33.0f,  16.0f, 6.0f,  88.0f, 2}, {-22.0f,  31.0f, 5.4f, 192.0f, 1},
        { -2.0f,  34.0f, 5.2f,  19.0f, 3}, { 16.0f,  30.0f, 6.3f, 144.0f, 1},
        { 32.0f,  21.0f, 5.7f, 230.0f, 0}, { 36.0f,   4.0f, 6.0f, 310.0f, 2},
        { 35.0f, -22.0f, 6.4f,  55.0f, 1}, { 18.0f, -36.0f, 6.2f, 175.0f, 0},
        { -6.0f, -38.0f, 5.9f, 260.0f, 2}, {-26.0f, -34.0f, 6.5f, 105.0f, 1},
        {-42.0f, -14.0f, 6.4f,  22.0f, 0}, { 41.0f, -10.0f, 6.1f, 198.0f, 3},
        { 26.0f, -32.0f, 5.5f,  77.0f, 2}, {-14.0f,  34.0f, 5.8f, 290.0f, 0}
    };
    const gps::Model3D* pinePtrs[4] = {&pineTallA, &pineTallB, &pineTallC, &pineDefaultA};
    for (const auto& t : trees) {
        addGrounded(pinePtrs[t.type % 4], t.x, t.z, t.yaw, t.s, true, true);
    }

    //rocks
    struct RockSpec { float x, z, s, yaw; int type; };
    const RockSpec rocks[] = {
        {-19.5f,  11.0f, 3.2f,  42.0f, 0}, { 19.0f,  -4.0f, 3.6f, 120.0f, 1},
        { 12.5f,  14.5f, 2.8f, 215.0f, 2}, { -5.0f, -18.5f, 4.1f,  85.0f, 1},
        { 23.0f,  16.0f, 4.5f, 310.0f, 0}, {-28.0f,  -2.0f, 4.8f,  15.0f, 1},
        {  3.5f, -23.0f, 3.9f, 190.0f, 0}, {-14.0f,  20.0f, 3.4f,  60.0f, 2},
        { 29.0f, -10.0f, 4.6f, 145.0f, 1}, {-21.0f, -15.0f, 3.7f, 250.0f, 0},
        {  7.0f,  21.0f, 3.1f,  30.0f, 2}, {-32.0f,  23.0f, 5.0f, 110.0f, 1}
    };
    const gps::Model3D* rockPtrs[3] = {&rockLargeA, &rockLargeB, &rockSmallA};
    for (const auto& rk : rocks) {
        addGrounded(rockPtrs[rk.type % 3], rk.x, rk.z, rk.yaw, rk.s, false, true);
    }

    cartPos.y = terrain.getHeightAt(cartPos.x, cartPos.z);
    updateCartCollider();
}

void initShaders() {
    basicShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
    terrainShader.loadShader("shaders/terrain.vert", "shaders/terrain.frag");
    depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
    skyboxShader.loadShader("shaders/skybox.vert", "shaders/skybox.frag");
    particleShader.loadShader("shaders/particle.vert", "shaders/particle.frag");
    hudShader.loadShader("shaders/hud.vert", "shaders/hud.frag");
}

struct LightingEnv {
    glm::vec3 dirLightDir;
    glm::vec3 dirLightColor;
    glm::vec3 ambientColor;
    glm::vec3 campfireColor;
    glm::vec3 lanternColor;
    glm::vec3 fogColor;
    float fogDensity;
    glm::mat4 lightSpaceMatrix;
};

LightingEnv computeLightingEnvironment() {
    LightingEnv env;

    //sun/moon interpolation
    float sunElev = glm::mix(21.0f, 34.0f, nightFactor);
    float sunAzim = glm::mix(-42.0f, -110.0f, nightFactor);
    env.dirLightDir = glm::normalize(glm::vec3(
        std::cos(glm::radians(sunElev)) * std::cos(glm::radians(sunAzim)),
        std::sin(glm::radians(sunElev)),
        std::cos(glm::radians(sunElev)) * std::sin(glm::radians(sunAzim))
    ));

    glm::vec3 duskSun(1.35f, 0.72f, 0.36f);
    glm::vec3 nightMoon(0.24f, 0.34f, 0.56f);
    env.dirLightColor = glm::mix(duskSun, nightMoon, nightFactor);

    glm::vec3 duskAmb(0.18f, 0.14f, 0.22f);
    glm::vec3 nightAmb(0.045f, 0.06f, 0.11f);
    env.ambientColor = glm::mix(duskAmb, nightAmb, nightFactor);

    //campfire flicker
    float flicker = 1.0f
        + 0.14f * std::sin(simTime * 11.3f)
        + 0.08f * std::sin(simTime * 23.7f + 1.2f)
        + 0.05f * std::cos(simTime * 37.1f);
    float nightBoost = glm::mix(1.0f, 1.35f, nightFactor);
    env.campfireColor = glm::vec3(3.4f, 1.38f, 0.34f) * flicker * nightBoost;

    float lanternPulse = 1.0f + 0.05f * std::sin(simTime * 6.5f);
    env.lanternColor = glm::vec3(2.35f, 1.55f, 0.65f) * lanternPulse * nightBoost;

    glm::vec3 duskFog(0.22f, 0.16f, 0.24f);
    glm::vec3 nightFog(0.028f, 0.038f, 0.075f);
    env.fogColor = glm::mix(duskFog, nightFog, nightFactor);
    env.fogDensity = glm::mix(0.0085f, 0.0115f, nightFactor);

    //texel-snapped shadow ortho
    const float orthoHalf = 46.0f;
    const glm::vec3 shadowFocus(0.0f, 2.0f, 0.0f);
    glm::mat4 lightView = glm::lookAt(shadowFocus + env.dirLightDir * 55.0f, shadowFocus, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::vec4 focusLS = lightView * glm::vec4(shadowFocus, 1.0f);
    float worldPerTexel = (2.0f * orthoHalf) / static_cast<float>(SHADOW_WIDTH);
    focusLS.x = std::floor(focusLS.x / worldPerTexel) * worldPerTexel;
    focusLS.y = std::floor(focusLS.y / worldPerTexel) * worldPerTexel;
    glm::mat4 lightProj = glm::ortho(
        focusLS.x - orthoHalf, focusLS.x + orthoHalf,
        focusLS.y - orthoHalf, focusLS.y + orthoHalf,
        5.0f, 105.0f
    );
    env.lightSpaceMatrix = lightProj * lightView;

    return env;
}

void drawModel(const gps::Shader& shader, const gps::Model3D& mdl, const glm::mat4& modelMat,
               const glm::mat4& viewMat, bool isShadowPass, bool windSway = false,
               const glm::vec3& emissive = glm::vec3(0.0f)) {
    shader.setMat4("model", modelMat);
    shader.setBool("uEnableWind", windSway && enableWind);

    if (!isShadowPass) {
        glm::mat3 normalMat = glm::mat3(glm::inverseTranspose(viewMat * modelMat));
        shader.setMat3("normalMatrix", normalMat);
        shader.setVec3("uEmissive", emissive);
    }

    mdl.Draw(shader, !isShadowPass);
}

void renderAllObjects(const gps::Shader& shader, const glm::mat4& viewMat, bool isShadowPass) {
    //farmhouse
    {
        float fhY = terrain.getHeightAt(FARMHOUSE_POS.x, FARMHOUSE_POS.z);
        glm::mat4 M(1.0f);
        M = glm::translate(M, glm::vec3(FARMHOUSE_POS.x, fhY - 0.084f * FARMHOUSE_SCALE, FARMHOUSE_POS.z));
        M = glm::rotate(M, glm::radians(FARMHOUSE_YAW), glm::vec3(0.0f, 1.0f, 0.0f));
        M = glm::scale(M, glm::vec3(FARMHOUSE_SCALE));
        drawModel(shader, farmhouseModel, M, viewMat, isShadowPass);
    }

    //windmill tower and rotor
    {
        float wmY = terrain.getHeightAt(WINDMILL_POS.x, WINDMILL_POS.z);
        glm::mat4 towerBase(1.0f);
        towerBase = glm::translate(towerBase, glm::vec3(WINDMILL_POS.x, wmY, WINDMILL_POS.z));
        towerBase = glm::rotate(towerBase, glm::radians(WINDMILL_YAW), glm::vec3(0.0f, 1.0f, 0.0f));
        towerBase = glm::scale(towerBase, glm::vec3(WINDMILL_SCALE));

        //ground floor
        drawModel(shader, wallBlockModel, towerBase, viewMat, isShadowPass);
        drawModel(shader, wallDoorModel,  glm::translate(towerBase, glm::vec3(0.015f, 0.0f, 0.0f)), viewMat, isShadowPass);

        //second floor
        glm::mat4 lvl2 = glm::translate(towerBase, glm::vec3(0.0f, 1.0f, 0.0f));
        drawModel(shader, wallBlockModel,  lvl2, viewMat, isShadowPass);
        drawModel(shader, wallWindowModel, glm::translate(lvl2, glm::vec3(0.015f, 0.0f, 0.0f)), viewMat, isShadowPass);

        //third floor
        glm::mat4 lvl3 = glm::translate(towerBase, glm::vec3(0.0f, 2.0f, 0.0f));
        drawModel(shader, wallWoodBlockModel, lvl3, viewMat, isShadowPass);
        drawModel(shader, wallWindowModel,    glm::translate(lvl3, glm::vec3(0.015f, 0.0f, 0.0f)), viewMat, isShadowPass);
        drawModel(shader, bannerRedModel,     glm::translate(lvl2, glm::vec3(0.11f, 0.0f, 0.0f)), viewMat, isShadowPass, enableWind);

        //roof
        glm::mat4 roofMat = glm::translate(towerBase, glm::vec3(0.0f, 3.0f, 0.0f));
        drawModel(shader, roofHighPointModel, roofMat, viewMat, isShadowPass);

        //spinning rotor
        glm::mat4 rotorMat = glm::translate(towerBase, glm::vec3(0.56f, 2.52f, 0.0f));
        rotorMat = glm::rotate(rotorMat, glm::radians(windmillAngle), glm::vec3(1.0f, 0.0f, 0.0f));
        rotorMat = glm::scale(rotorMat, glm::vec3(0.86f));
        drawModel(shader, windmillRotorModel, rotorMat, viewMat, isShadowPass);
    }

    //cart and wheels
    {
        glm::mat4 cartBase = buildCartMatrix();
        drawModel(shader, cartBodyModel, cartBase, viewMat, isShadowPass);

        //center wheel and undo camber
        const glm::vec3 wheelLocalCenter(0.3181f, 0.2416f, 0.0f);
        const float wheelRadius = 0.2416f;
        const float wheelCamberUnrotDeg = 15.0f;
        struct WheelOffset { float dx; float dz; bool leftSide; };
        const WheelOffset wheelOffsets[4] = {
            {  0.355f,  0.28f, false }, //rear right
            { -0.355f,  0.28f, true  }, //rear left
            {  0.355f, -0.34f, false }, //front right
            { -0.355f, -0.34f, true  }  //front left
        };

        for (const auto& wo : wheelOffsets) {
            glm::mat4 wMat = glm::translate(cartBase, glm::vec3(wo.dx, wheelRadius, wo.dz));
            if (wo.leftSide) {
                wMat = glm::rotate(wMat, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
                wMat = glm::rotate(wMat, -cartWheelAngle, glm::vec3(1.0f, 0.0f, 0.0f));
            } else {
                wMat = glm::rotate(wMat, cartWheelAngle, glm::vec3(1.0f, 0.0f, 0.0f));
            }
            wMat = glm::rotate(wMat, glm::radians(wheelCamberUnrotDeg), glm::vec3(0.0f, 0.0f, 1.0f));
            wMat = glm::translate(wMat, -wheelLocalCenter);
            drawModel(shader, wheelModel, wMat, viewMat, isShadowPass);
        }
    }

    //hanging lantern post
    {
        float lpY = terrain.getHeightAt(LANTERN_POST_POS.x, LANTERN_POST_POS.z);
        glm::mat4 postBase(1.0f);
        postBase = glm::translate(postBase, glm::vec3(LANTERN_POST_POS.x, lpY, LANTERN_POST_POS.z));
        postBase = glm::rotate(postBase, glm::radians(LANTERN_POST_YAW), glm::vec3(0.0f, 1.0f, 0.0f));

        //post
        glm::mat4 vPost = glm::scale(postBase, glm::vec3(1.35f, 3.1f, 1.35f));
        drawModel(shader, pillarWoodModel, vPost, viewMat, isShadowPass);

        //arm
        glm::mat4 hArm = glm::translate(postBase, glm::vec3(0.0f, 2.95f, 0.0f));
        hArm = glm::rotate(hArm, glm::radians(-90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        hArm = glm::scale(hArm, glm::vec3(1.1f, 1.15f, 1.1f));
        drawModel(shader, pillarWoodModel, hArm, viewMat, isShadowPass);

        //swinging lantern
        const float lanternScale = 1.95f;
        const float lanternTopY = 0.388f;
        glm::mat4 swingMat = glm::translate(postBase, glm::vec3(1.05f, 2.90f, 0.0f));
        swingMat = glm::rotate(swingMat, lanternSwingAngle, glm::vec3(0.0f, 0.0f, 1.0f));
        swingMat = glm::rotate(swingMat, lanternSwingAngle * 0.45f, glm::vec3(1.0f, 0.0f, 0.0f));
        swingMat = glm::scale(swingMat, glm::vec3(lanternScale));
        swingMat = glm::translate(swingMat, glm::vec3(0.0f, -lanternTopY, 0.0f));

        drawModel(shader, hangingLanternCandleModel, swingMat, viewMat, isShadowPass, false, glm::vec3(0.95f, 0.55f, 0.14f));
        drawModel(shader, hangingLanternGlassModel,  swingMat, viewMat, isShadowPass, false, glm::vec3(0.35f, 0.22f, 0.08f));

        if (!isShadowPass) {
            lanternLightPosWorld = glm::vec3(swingMat * glm::vec4(0.0f, 0.16f, 0.0f, 1.0f));
        }
    }

    //static props
    for (const auto& prop : villageProps) {
        glm::mat4 M(1.0f);
        M = glm::translate(M, prop.pos);
        M = glm::rotate(M, glm::radians(prop.yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
        M = glm::scale(M, glm::vec3(prop.scale));
        drawModel(shader, *prop.model, M, viewMat, isShadowPass, prop.windSway, glm::vec3(0.0f));
    }
}

void bindLightingUniforms(const gps::Shader& shader, const LightingEnv& env,
                          const glm::mat4& viewMat, int shadingMode) {
    shader.useShaderProgram();
    shader.setMat4("view", viewMat);
    shader.setMat4("projection", projection);
    shader.setMat4("lightSpaceTrMatrix", env.lightSpaceMatrix);
    shader.setInt("uShadingMode", shadingMode);

    shader.setVec3("uLightDirWorld", env.dirLightDir);
    shader.setVec3("uLightColor", env.dirLightColor);
    shader.setVec3("uAmbientColor", env.ambientColor);

    shader.setVec3("uPointPos1World", campfirePosWorld);
    shader.setVec3("uPointColor1", env.campfireColor);

    shader.setVec3("uPointPos2World", lanternLightPosWorld);
    shader.setVec3("uPointColor2", env.lanternColor);

    shader.setBool("uFlashlightOn", flashlightOn);
    shader.setVec3("uSpotPosWorld", myCamera.getPosition());
    shader.setVec3("uSpotDirWorld", myCamera.getFrontDirection());
    shader.setVec3("uSpotColor", glm::vec3(2.4f, 2.45f, 2.6f));

    shader.setBool("uEnableFog", enableFog);
    shader.setVec3("uFogColor", env.fogColor);
    shader.setFloat("uFogDensity", env.fogDensity);

    shader.setFloat("uTime", simTime);
    shader.setFloat("uWindStrength", enableWind ? 1.0f : 0.0f);

    //shadow map unit 3
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    shader.setInt("shadowMap", 3);
}

void renderScene(int viewportW, int viewportH) {
    LightingEnv env = computeLightingEnvironment();

    //update lantern light pos
    {
        float lpY = terrain.getHeightAt(LANTERN_POST_POS.x, LANTERN_POST_POS.z);
        glm::mat4 postBase(1.0f);
        postBase = glm::translate(postBase, glm::vec3(LANTERN_POST_POS.x, lpY, LANTERN_POST_POS.z));
        postBase = glm::rotate(postBase, glm::radians(LANTERN_POST_YAW), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 swingMat = glm::translate(postBase, glm::vec3(1.05f, 2.90f, 0.0f));
        swingMat = glm::rotate(swingMat, lanternSwingAngle, glm::vec3(0.0f, 0.0f, 1.0f));
        swingMat = glm::rotate(swingMat, lanternSwingAngle * 0.45f, glm::vec3(1.0f, 0.0f, 0.0f));
        swingMat = glm::scale(swingMat, glm::vec3(1.95f));
        swingMat = glm::translate(swingMat, glm::vec3(0.0f, -0.388f, 0.0f));
        lanternLightPosWorld = glm::vec3(swingMat * glm::vec4(0.0f, 0.16f, 0.0f, 1.0f));
    }

    //shadow depth pass
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    glCullFace(GL_BACK);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.2f, 4.0f);

    depthMapShader.useShaderProgram();
    depthMapShader.setMat4("lightSpaceTrMatrix", env.lightSpaceMatrix);
    depthMapShader.setFloat("uTime", simTime);
    depthMapShader.setFloat("uWindStrength", enableWind ? 1.0f : 0.0f);
    depthMapShader.setBool("uEnableWind", false);
    depthMapShader.setMat4("model", glm::mat4(1.0f));
    terrain.Draw(depthMapShader, false);

    renderAllObjects(depthMapShader, glm::mat4(1.0f), true);

    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    //main render pass
    glViewport(0, 0, viewportW, viewportH);
    glClearColor(env.fogColor.r, env.fogColor.g, env.fogColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 viewMat = myCamera.getViewMatrix();
    int shadingMode = (currentViewMode == ViewMode::POLYGONAL) ? 1 : 0;

    glPolygonMode(GL_FRONT_AND_BACK, (currentViewMode == ViewMode::WIREFRAME) ? GL_LINE : GL_FILL);

    //terrain
    bindLightingUniforms(terrainShader, env, viewMat, shadingMode);
    terrainShader.setMat4("model", glm::mat4(1.0f));
    terrainShader.setMat3("normalMatrix", glm::mat3(glm::inverseTranspose(viewMat)));
    terrain.Draw(terrainShader, true);

    //scene objects
    bindLightingUniforms(basicShader, env, viewMat, shadingMode);
    renderAllObjects(basicShader, viewMat, false);

    //skybox, particles, hud
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    skybox.Draw(skyboxShader, viewMat, projection, nightFactor, env.fogColor, enableFog);
    particles.Draw(particleShader, viewMat, projection, enableSnow);
    helpOverlay.Draw(hudShader, viewportW, viewportH, helpOverlayAlpha);
}

void updateSimulation(float dt) {
    simTime += dt;

    //help overlay fade
    float targetHelpAlpha = showHelpOverlay ? 1.0f : 0.0f;
    if (helpOverlayAlpha < targetHelpAlpha) {
        helpOverlayAlpha = std::min(targetHelpAlpha, helpOverlayAlpha + dt * 7.5f);
    } else if (helpOverlayAlpha > targetHelpAlpha) {
        helpOverlayAlpha = std::max(targetHelpAlpha, helpOverlayAlpha - dt * 7.5f);
    }

    //windmill spin
    float rotorSpeed = enableWind ? 34.0f : 12.0f;
    windmillAngle = std::fmod(windmillAngle + rotorSpeed * dt, 360.0f);

    //lantern swing
    float swingAmp = enableWind ? 0.24f : 0.08f;
    lanternSwingAngle = swingAmp * std::sin(simTime * 2.1f);

    //day/night cycle
    if (autoDayNight) {
        nightFactor = 0.5f - 0.5f * std::cos(simTime * 0.25f);
    }
    if (pressedKeys[GLFW_KEY_M]) {
        nightFactor = glm::clamp(nightFactor - 0.45f * dt, 0.0f, 1.0f);
    }
    if (pressedKeys[GLFW_KEY_COMMA]) {
        nightFactor = glm::clamp(nightFactor + 0.45f * dt, 0.0f, 1.0f);
    }

    //camera or tour
    bool userMoved = pressedKeys[GLFW_KEY_W] || pressedKeys[GLFW_KEY_S] ||
                     pressedKeys[GLFW_KEY_A] || pressedKeys[GLFW_KEY_D];
    if (userMoved && cameraTour.isActive()) {
        cameraTour.setActive(false);
    }

    if (cameraTour.isActive()) {
        cameraTour.update(dt, myCamera);
    } else {
        float camSpeed = (pressedKeys[GLFW_KEY_LEFT_SHIFT] || pressedKeys[GLFW_KEY_RIGHT_SHIFT]) ? 16.0f : 7.5f;
        if (pressedKeys[GLFW_KEY_W]) myCamera.move(gps::MOVE_FORWARD,  camSpeed * dt, walkMode);
        if (pressedKeys[GLFW_KEY_S]) myCamera.move(gps::MOVE_BACKWARD, camSpeed * dt, walkMode);
        if (pressedKeys[GLFW_KEY_A]) myCamera.move(gps::MOVE_LEFT,     camSpeed * dt, walkMode);
        if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT,    camSpeed * dt, walkMode);

        glm::vec3 resolved = collisionManager.resolveCameraPosition(
            myCamera.getPosition(), terrain, 0.75f, 1.85f, walkMode
        );
        myCamera.setPosition(resolved);
    }

    //cart controls
    const float cartMoveSpeed = 4.2f * dt;
    const float cartTurnSpeed = 68.0f * dt;
    const float cartScaleSpeed = 0.9f * dt;
    const float wheelLocalRadius = 0.2416f;

    if (pressedKeys[GLFW_KEY_J]) cartYawDeg += cartTurnSpeed;
    if (pressedKeys[GLFW_KEY_L]) cartYawDeg -= cartTurnSpeed;

    float moveDelta = 0.0f;
    if (pressedKeys[GLFW_KEY_I]) moveDelta += cartMoveSpeed;
    if (pressedKeys[GLFW_KEY_K]) moveDelta -= cartMoveSpeed;

    if (std::abs(moveDelta) > 1e-6f) {
        glm::vec3 forward(std::sin(glm::radians(cartYawDeg)), 0.0f, std::cos(glm::radians(cartYawDeg)));
        glm::vec3 nextPos = cartPos + forward * moveDelta;
        float limit = terrain.getHalfSize() - 16.0f;
        nextPos.x = glm::clamp(nextPos.x, -limit, limit);
        nextPos.z = glm::clamp(nextPos.z, -limit, limit);
        float actualDist = glm::length(glm::vec2(nextPos.x - cartPos.x, nextPos.z - cartPos.z));
        float sign = (moveDelta >= 0.0f) ? 1.0f : -1.0f;
        cartWheelAngle += sign * (actualDist / (wheelLocalRadius * cartScale));
        cartPos = nextPos;
    }

    if (pressedKeys[GLFW_KEY_U]) cartScale = glm::clamp(cartScale - cartScaleSpeed, 1.2f, 4.5f);
    if (pressedKeys[GLFW_KEY_O]) cartScale = glm::clamp(cartScale + cartScaleSpeed, 1.2f, 4.5f);
    cartPos.y = terrain.getHeightAt(cartPos.x, cartPos.z);
    updateCartCollider();

    //update particles
    particles.update(dt, simTime, myCamera.getPosition(), campfirePosWorld, enableWind ? 0.9f : 0.1f, enableSnow);
}

int main() {
    try {
        myWindow.Create(1280, 800, "Alpine Village at Dusk - OpenGL 4.1");
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    //gl state
    glDisable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glEnable(GL_MULTISAMPLE);

    try {
        initShadowMap();
        initShaders();
        initScene();
    } catch (const std::exception& e) {
        std::cerr << "Initialization failed: " << e.what() << std::endl;
        myWindow.Delete();
        return EXIT_FAILURE;
    }

    if (glCheckError() != GL_NO_ERROR) {
        std::cerr << "OpenGL error detected during initialization!" << std::endl;
        myWindow.Delete();
        return EXIT_FAILURE;
    }

    updateProjection(myWindow.getFramebufferWidth(), myWindow.getFramebufferHeight());
    glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetFramebufferSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    double lastTime = glfwGetTime();
    double fpsTimer = lastTime;
    int frameCount = 0;

    while (!glfwWindowShouldClose(myWindow.getWindow())) {
        double now = glfwGetTime();
        float dt = static_cast<float>(now - lastTime);
        lastTime = now;
        dt = glm::clamp(dt, 0.0001f, 0.05f);

        updateSimulation(dt);
        renderScene(myWindow.getFramebufferWidth(), myWindow.getFramebufferHeight());

        glfwSwapBuffers(myWindow.getWindow());
        glfwPollEvents();

        frameCount++;
        if (now - fpsTimer >= 0.5) {
            double fps = static_cast<double>(frameCount) / (now - fpsTimer);
            const char* modeStr = "Solid";
            switch (currentViewMode) {
                case ViewMode::SOLID:     modeStr = "Solid"; break;
                case ViewMode::WIREFRAME: modeStr = "Wireframe"; break;
                case ViewMode::POLYGONAL: modeStr = "Polygonal"; break;
                case ViewMode::SMOOTH:    modeStr = "Smooth"; break;
            }
            std::ostringstream title;
            title << std::fixed << std::setprecision(0)
                  << "Alpine Village at Dusk | " << fps << " FPS"
                  << " | View: " << modeStr
                  << " | " << (walkMode ? "Walk" : "FreeFly")
                  << (cameraTour.isActive() ? " | Tour" : "")
                  << (flashlightOn ? " | Light:ON" : "")
                  << (enableFog ? " | Fog" : "")
                  << (enableSnow ? " | Snow" : "")
                  << " | [H] Help";
            glfwSetWindowTitle(myWindow.getWindow(), title.str().c_str());
            frameCount = 0;
            fpsTimer = now;
        }
    }

    glDeleteTextures(1, &depthMapTexture);
    glDeleteFramebuffers(1, &shadowMapFBO);
    myWindow.Delete();
    return EXIT_SUCCESS;
}
