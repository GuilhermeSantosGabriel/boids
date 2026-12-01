#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "AquariumRenderer.hpp"
#include "BoidSimulation.hpp"
#include "Camera.hpp"
#include "FishRenderer.hpp"
#include "BackgroundRenderer.hpp"

#include <algorithm>
#include <iostream>
#include <vector>
#include <string>

namespace {
constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 800;
Camera* gCamera = nullptr;
bool gFirstMouse = true;
float gLastMouseX = WINDOW_WIDTH * 0.5f;
float gLastMouseY = WINDOW_HEIGHT * 0.5f;
bool gMouseCaptured = true;



void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

void mouseCallback(GLFWwindow*, double xPosition, double yPosition)
{
    const float x = static_cast<float>(xPosition);
    const float y = static_cast<float>(yPosition);
    if (gFirstMouse) {
        gLastMouseX = x;
        gLastMouseY = y;
        gFirstMouse = false;
    }
    const float xOffset = x - gLastMouseX;
    const float yOffset = gLastMouseY - y;
    gLastMouseX = x;
    gLastMouseY = y;
    if (gMouseCaptured && gCamera) gCamera->processMouse(xOffset, yOffset);
}

void scrollCallback(GLFWwindow*, double, double yOffset)
{
    if (gCamera) gCamera->processScroll(static_cast<float>(yOffset));
}

void processContinuousInput(GLFWwindow* window, Camera& camera, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.processKeyboard(0, dt);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.processKeyboard(1, dt);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.processKeyboard(2, dt);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.processKeyboard(3, dt);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) camera.processKeyboard(4, dt);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) camera.processKeyboard(5, dt);
}

bool pressedOnce(GLFWwindow* window, int key, bool& wasDown)
{
    const bool isDown = glfwGetKey(window, key) == GLFW_PRESS;
    const bool pressed = isDown && !wasDown;
    wasDown = isDown;
    return pressed;
}
}
int main()
{
    // FISH CONFIGURATION
    std::vector<FishSchool> schools(8);

    schools[0].name = "Red";
    schools[0].textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_1.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_14.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_31.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_40.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_53.png"
    };

    schools[1].name = "Blue";
    schools[1].textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_3.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_50.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_2.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_18.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_21.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_23.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_24.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_27.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_28.png"
    };

    schools[2].name = "Yellow";
    schools[2].textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_22.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_25.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_29.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_32.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_37.png"
    };

    schools[3].name = "Green";
    schools[3].textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_8.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_16.png",
        std::string(BOIDS_ASSET_DIR) + "/textures/fish_20.png"
    };


    // THE SAME
    schools[4].name = "uhh";
    schools[4].textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/coastal_fish_107.png",
    };
    schools[4].scale = 1.3f;
    schools[4].maxSpeed = 8.0f;
    schools[4].personalSpace = 0.9f;
    //sardines can have a lot more sardines with them
    schools[4].neighborRadius = 5.0;

    schools[5].name = "uhh2";
    schools[5].textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/coastal_fish_107.png",
    };
    schools[5].scale = 1.3f;
    schools[5].maxSpeed = 4.5f;

    schools[6].name = "swordfishes";
    schools[6].textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/coastal_fish_45.png",
    };
    schools[6].scale = 4.5f;
    schools[6].personalSpace = 2.0f;
    schools[6].minSpeed = 3.0f;
    schools[6].maxSpeed = 9.0f;
    schools[6].fearRadius = 4.5f;
    schools[6].fearStrength = 25.0f;
    schools[6].isPredator = true;

    schools[7].name = "sharks";
    schools[7].textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/coastal_fish_68.png",
    };
    schools[7].scale = 6.5f;
    schools[7].personalSpace = 2.0f;
    schools[7].minSpeed = 3.0f;
    schools[7].maxSpeed = 6.0f;
    schools[7].fearRadius = 5.5f;
    schools[7].fearStrength = 25.0f;
    schools[7].isPredator = true;

    schools[0].count = 150; // Red
    schools[1].count = 150; // Blue
    schools[2].count = 100; // Yellow
    schools[3].count = 90;  // Green
    schools[4].count = 100;   // Uhh
    schools[5].count = 50;   // Uhh2
    schools[6].count = 2;   // Swordfish
    schools[7].count = 2;   // Shark

    if (!glfwInit()) {
        std::cerr << "ERROR: GLFW initialization failed.\n";
        return 1;
    }

    // WINDOW CONFIGURATION
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        "Boids Aquarium | 3D Boids",
        nullptr,
        nullptr
    );

    if (!window) {
        std::cerr << "ERROR: GLFW could not create an OpenGL 3.3 window.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "ERROR: GLAD initialization failed.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    std::cout << "OpenGL: " << glGetString(GL_VERSION) << '\n';
    std::cout << "GLSL:   " << glGetString(GL_SHADING_LANGUAGE_VERSION) << "\n\n";

    std::cout << "CONTROLS\n"
              << "  Mouse       Look around\n"
              << "  W A S D     Move camera\n"
              << "  E / Q       Move camera up / down\n"
              << "  Scroll      Zoom (change FOV)\n"
              << "  M           Capture / release mouse\n"
              << "  P           Pause / resume simulation\n"
              << "  R           Reset fish positions\n"
              << "  - / =       Decrease / increase fish count\n"
              << "  ESC         Exit\n\n";

    int exitCode = 0;

    try {
        {
            Camera camera({0.0f, 0.0f, 13.5f});
            gCamera = &camera;

            // Create and configure the simulation.
            BoidSimulation simulation(644, schools);

            // The renderer loads all textures belonging to all schools.
            BackgroundRenderer backgroundRenderer;
            FishRenderer fishRenderer(simulation.schools());
            AquariumRenderer aquariumRenderer;

            glEnable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glEnable(GL_MULTISAMPLE);

            bool previousP = false;
            bool previousR = false;
            bool previousM = false;
            bool previousMinus = false;
            bool previousEqual = false;

            float previousTime = static_cast<float>(glfwGetTime());
            float titleTimer = 0.0f;
            unsigned int frames = 0;

            while (!glfwWindowShouldClose(window)) {
                const float currentTime = static_cast<float>(glfwGetTime());
                const float deltaTime = std::min(currentTime - previousTime, 0.05f);
                previousTime = currentTime;

                titleTimer += deltaTime;
                ++frames;

                processContinuousInput(window, camera, deltaTime);

                if (pressedOnce(window, GLFW_KEY_P, previousP))
                    simulation.togglePaused();

                if (pressedOnce(window, GLFW_KEY_R, previousR))
                    simulation.reset();

                if (pressedOnce(window, GLFW_KEY_M, previousM)) {
                    gMouseCaptured = !gMouseCaptured;
                    gFirstMouse = true;

                    glfwSetInputMode(
                        window,
                        GLFW_CURSOR,
                        gMouseCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL
                    );
                }

                if (pressedOnce(window, GLFW_KEY_MINUS, previousMinus)) {
                    simulation.setCount(
                        simulation.boids().size() > 5
                            ? simulation.boids().size() - 5
                            : 1
                    );
                }

                if (pressedOnce(window, GLFW_KEY_EQUAL, previousEqual)) {
                    simulation.setCount(
                        std::min<std::size_t>(1000, simulation.boids().size() + 5)
                    );
                }

                if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
                    glfwSetWindowShouldClose(window, true);

                simulation.update(deltaTime);

                // RENDERING
                int framebufferWidth = 0;
                int framebufferHeight = 0;

                glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

                if (framebufferHeight == 0)
                    framebufferHeight = 1;

                glViewport(0, 0, framebufferWidth, framebufferHeight);

                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

                backgroundRenderer.draw(static_cast<float>(glfwGetTime()));

                const glm::mat4 view = camera.viewMatrix();

                const glm::mat4 projection = camera.projectionMatrix(
                    static_cast<float>(framebufferWidth) /
                    static_cast<float>(framebufferHeight)
                );

                aquariumRenderer.draw(view, projection);

                // Draw fish using their individual textures.
                fishRenderer.draw(
                    simulation.boids(),
                    simulation.schools(),
                    view,
                    projection,
                    camera.right(),
                    camera.up()
                );

                // UPDATE WINDOW TITLE
                if (titleTimer >= 0.5f) {
                    const int fps = static_cast<int>(frames / titleTimer);

                    const std::string state =
                        simulation.paused() ? "PAUSED" : "RUNNING";

                    const std::string title =
                        "Boids Aquarium | " + state + " | " +
                        std::to_string(simulation.boids().size()) +
                        " fish | " + std::to_string(fps) + " FPS";

                    glfwSetWindowTitle(window, title.c_str());

                    titleTimer = 0.0f;
                    frames = 0;
                }

                glfwSwapBuffers(window);
                glfwPollEvents();
            }

            gCamera = nullptr;
        }
    }
    catch (const std::exception& exception) {
        std::cerr << "FATAL: " << exception.what() << '\n';
        exitCode = 1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return exitCode;
}