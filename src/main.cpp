#include <glad\glad.h>
#include <GLFW\glfw3.h>
#include <fstream>

#include <glm.hpp>
#include <json.hpp>

#include "utils\logger.hpp"
#include "utils\screenshoter.hpp"
#include "input\callback.hpp"
#include "input\eventController.hpp"
#include "graphics\shaderLoader.hpp"
#include "graphics\meshController.hpp"
#include "graphics\textureController.hpp"
#include "graphics\freeCamera.hpp"
#include "engine\pipeline\ShadersPipelineController.hpp"

using std::cout, std::cin;
using std::string, std::to_string;
using nlohmann::json;

int main(int argc, char* argv[]) {
    std::system("cls");

    Logger logger("Global");
    cout << "\n\n";

    string instanceName{};
#ifdef DEBUG
    instanceName = "DEBUG";

    ShadersPipeline::logger.setMesTypeEnaible(Logger::DEBUG0, true);
#else
    if (argc >= 2) {
        instanceName = argv[1];
    } else {
        cout << "instance name does not getted as argument, type instance name: ";
        cin >> instanceName;
    }
#endif
    logger.logMessage(Logger::INFO, "Running instance \"" + instanceName + "\"");

    string instancePath{ "resources\\instances\\" + instanceName + "\\" };
    string instanceConfigPath{ instancePath + "instanceConfig.json" };

    logger.logMessage(Logger::INFO, "Opening instance config file");
    std::ifstream instanceConfigFile(instanceConfigPath, std::ios::in);
    json instanceConfig;
    if (instanceConfigFile.is_open()) {
        try {
            instanceConfig = json::parse(instanceConfigFile);
        } catch(nlohmann::json_abi_v3_12_0::detail::parse_error) {
            logger.logMessage(Logger::ERROR, "Instance config parse error");
            return -1;
        }
        instanceConfigFile.close();
    } else {
        logger.logMessage(Logger::ERROR, "File " + instanceConfigPath + " not opened");
        return -1;
    }
    logger.logMessage(Logger::INFO, "Instance config file successfuly loaded");

    auto tryToGetConfig{ [&logger, &instanceConfig]<typename T>(const string& valueName, T defaultValue) {
        if (!instanceConfig[valueName].is_null()) {
            try {
                T temp = instanceConfig[valueName];
                return temp;
            } catch(nlohmann::json_abi_v3_12_0::detail::type_error) {
                logger.logMessage(Logger::WARNING, "Term \"" + valueName + "\" in instance config has wrong type, set by default");
                return defaultValue;
            }
        } else {
            logger.logMessage(Logger::WARNING, "Term \"" + valueName + "\" in instance config not found, set by default");
            return defaultValue;
        }
    } };

    bool fullscreen{ tryToGetConfig.template operator()<bool>("fullscreen", false) };
    bool borderless{ false };
    if (!fullscreen) {
        borderless = tryToGetConfig.template operator()<bool>("borderless", false);
    }

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    if (borderless) {
        glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    }

    GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* videoMode = glfwGetVideoMode(primaryMonitor);
    GLFWwindow* window;

    if (fullscreen || borderless) {
        Event::init(videoMode->width, videoMode->height);
    } else {
        Event::init(tryToGetConfig.template operator()<int>("width", 1000), tryToGetConfig.template operator()<int>("height", 1000));
    }
    string windowTitle = "Shader Engine 0.1.0 - " + instanceName;
    if (fullscreen) {
        window = glfwCreateWindow(Event::winWidth, Event::winHeight, windowTitle.c_str(), primaryMonitor, NULL);
    } else {
        window = glfwCreateWindow(Event::winWidth, Event::winHeight, windowTitle.c_str(), NULL, NULL);
    }
    

    if (window == NULL) {
        logger.logMessage(Logger::ERROR, "Failed to create window");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        logger.logMessage(Logger::ERROR, "Failed to intialize GLAD");
        return -1;
    }

    glfwSetFramebufferSizeCallback(window, frameBufferSizeCallback);
    glfwSetScrollCallback(window, scrollCallback);

    Shader finalShader;
    finalShader.attachCompile("resources\\commonShaders\\finalShader.vert", GL_VERTEX_SHADER);
    finalShader.attachCompile("resources\\commonShaders\\finalShader.frag", GL_FRAGMENT_SHADER);
    finalShader.link();

    const float canvasVertices[] = {
        -1.f, -1.f,     0.f, 0.f,
        -1.f,  1.f,     0.f, 1.f,
         1.f, -1.f,     1.f, 0.f,
         1.f,  1.f,     1.f, 1.f,
    };
    const unsigned canvasIndices[] = {
        0, 3, 2,
        0, 1, 3,
    };

    Mesh canvas(canvasVertices, 4, 4, canvasIndices, 6);
    canvas.setAttribPointer(0, 2, 0);
    canvas.setAttribPointer(1, 2, 2);

    glm::vec2 planeOffset{};
    float scaleParameter{ 1.f };
    float shiftParameter{};

    glm::vec2 cursorPosition{};

    FreeCamera freeCamera(70.f, 0.1f, 10.f);
    double cameraSpeed = 1.f;
    float cameraSensivity = 0.1f;

    double time{};

    float timeMod{};
    float timeSpeed{ 1.f };

    double frameRate{ tryToGetConfig.template operator()<double>("frameRate", 60.) };
    double frameTime{};
    double frameDelta{};
    double frameDeltaMin{};

    bool logFPS{ tryToGetConfig.template operator()<bool>("logFPS", false) };
    double infoTime{};
    double infoRate{ tryToGetConfig.template operator()<double>("infoRate", 1.) };

    int screenshotWidth{ tryToGetConfig.template operator()<int>("screenshotWidth", Event::winWidth) };
    int screenshotHeight{ tryToGetConfig.template operator()<int>("screenshotHeight", Event::winHeight) };

    UniformFloatMap uniformParameters = {
        { "@width", [](int dim){ return static_cast<float>(Event::winWidth); } },
        { "@height", [](int dim){ return static_cast<float>(Event::winHeight); } },

        { "@time", [&timeMod](int dim){ return static_cast<float>(timeMod); } },

        { "@planeOffset#2", [&planeOffset](int dim){
            if (dim == 1) { return planeOffset.y; }
            return planeOffset.x;
        } },
        { "@scale", [&scaleParameter](int dim){ return static_cast<float>(scaleParameter); } },
        { "@shift", [&shiftParameter](int dim){ return static_cast<float>(shiftParameter); } },

        { "@scroll", [](int dim){ return static_cast<float>(Event::mouseScroll); } },
         
        { "@cursorPosition#2", [&cursorPosition](int dim){
            if (dim == 1) { return cursorPosition.y; }
            return cursorPosition.x;
        } },

        { "@cameraSpeed", [&cameraSpeed](int dim){ return static_cast<float>(cameraSpeed); } },
        { "@cameraFov", [&freeCamera](int dim){ return static_cast<float>(freeCamera.getFov()); } },
        { "@cameraPosition#3", [&freeCamera](int dim){
            if (dim == 2) { return static_cast<float>(freeCamera.position.z); }
            if (dim == 1) { return static_cast<float>(freeCamera.position.y); }
            return static_cast<float>(freeCamera.position.x);
        } },
        { "@cameraForward#3", [&freeCamera](int dim){
            if (dim == 2) { return static_cast<float>(freeCamera.dirForward.z); }
            if (dim == 1) { return static_cast<float>(freeCamera.dirForward.y); }
            return static_cast<float>(freeCamera.dirForward.x);
        } },
        { "@cameraRight#3", [&freeCamera](int dim){
            if (dim == 2) { return static_cast<float>(freeCamera.dirRight.z); }
            if (dim == 1) { return static_cast<float>(freeCamera.dirRight.y); }
            return static_cast<float>(freeCamera.dirRight.x);
        } },
        { "@cameraUp#3", [&freeCamera](int dim){
            if (dim == 2) { return static_cast<float>(freeCamera.dirUp.z); }
            if (dim == 1) { return static_cast<float>(freeCamera.dirUp.y); }
            return static_cast<float>(freeCamera.dirUp.x);
        } },
    };

    ShadersPipeline pipeline(instancePath, "pipelineConfig.json");
    pipeline.oneShotStep(uniformParameters);

    logger.logMessage(Logger::INFO, "Running main cycle");
    while(!glfwWindowShouldClose(window)) {
        time = glfwGetTime();

        if (time - frameTime >= 1. / frameRate) {
            frameDelta = time - frameTime;
            frameTime = time;

            timeMod += frameDelta * timeSpeed;

            glfwPollEvents();
            Event::update(window);
            freeCamera.updateAspect();

            if (Event::keyHold[GLFW_KEY_ESCAPE]) {
                glfwSetWindowShouldClose(window, 1);
            }

            if (Event::keyPressed[GLFW_KEY_R]) {
                if (Event::keyHold[GLFW_KEY_LEFT_SHIFT]) {
                    if (Event::keyHold[GLFW_KEY_LEFT_ALT]) {
                        pipeline.destroyAll();
                        pipeline.loadConfig(instancePath + "pipelineConfig.json");
                    } else {
                        pipeline.loadTextureFiles();
                    }
                }
                pipeline.oneShotStep(uniformParameters);
            }

            if (Event::keyPressed[GLFW_KEY_H]) {
                cout << "\033[36m" << "Engine uniform parameters:\n";
                for (auto it{ uniformParameters.begin() }; it != uniformParameters.end(); it++) {
                    cout << it->first << '\n';
                }
                cout << "\033[0m";
            }

            if (Event::keyPressed[GLFW_KEY_PERIOD]){
                timeSpeed *= 2.f;
            }
            if (Event::keyPressed[GLFW_KEY_COMMA]) {
                timeSpeed /= 2.f;
            }

            planeOffset.x += (float)frameDelta * (-1.f * (float)Event::keyHold[GLFW_KEY_J] + 1.f * (float)Event::keyHold[GLFW_KEY_L]);
            planeOffset.y += (float)frameDelta * (-1.f * (float)Event::keyHold[GLFW_KEY_K] + 1.f * (float)Event::keyHold[GLFW_KEY_I]);

            shiftParameter += (float)frameDelta * (-1.f * (float)Event::keyHold[GLFW_KEY_KP_SUBTRACT] + 1.f * (float)Event::keyHold[GLFW_KEY_KP_ADD]);
            
            if (Event::keyHold[GLFW_KEY_KP_MULTIPLY]) {
                scaleParameter *= (1.f + frameDelta);
            }
            if (Event::keyHold[GLFW_KEY_KP_DIVIDE]) {
                scaleParameter /= (1.f + frameDelta);
            }

            if (Event::mouseScrollUp) {
                cameraSpeed *= 1.5f;
            }
            if (Event::mouseScrollDown) {
                cameraSpeed /= 1.5f;
            }

            if (Event::keyHold[GLFW_KEY_PAGE_UP]) {
                freeCamera.setFov(freeCamera.getFov() / (1.f + frameDelta));
            }
            if (Event::keyHold[GLFW_KEY_PAGE_DOWN]) {
                freeCamera.setFov(freeCamera.getFov() * (1.f + frameDelta));
            }

            freeCamera.rotateRelative(
                (float)Event::keyHold[GLFW_KEY_UP] * -(float)frameDelta + (float)Event::keyHold[GLFW_KEY_DOWN] * (float)frameDelta,
                (float)Event::keyHold[GLFW_KEY_LEFT] * -(float)frameDelta + (float)Event::keyHold[GLFW_KEY_RIGHT] * (float)frameDelta,
                (float)Event::keyHold[GLFW_KEY_Q] * -(float)frameDelta + (float)Event::keyHold[GLFW_KEY_E] * (float)frameDelta
            );

            if (Event::mouseButtonHold[GLFW_MOUSE_BUTTON_RIGHT] || Event::cursolLocked) {
                freeCamera.rotateRelative(
                    (float)(Event::getMouseShiftY()) * glm::radians(freeCamera.getFov() / 90.f * cameraSensivity),
                    (float)(Event::getMouseShiftX()) * glm::radians(freeCamera.getFov() / 90.f * cameraSensivity),
                    0.f
                );
            }

            freeCamera.moveRelative(
                frameDelta * cameraSpeed * (-1. * (double)Event::keyHold[GLFW_KEY_A] + 1. * (double)Event::keyHold[GLFW_KEY_D]),
                frameDelta * cameraSpeed * (-1. * (double)Event::keyHold[GLFW_KEY_LEFT_CONTROL] + 1. * (double)Event::keyHold[GLFW_KEY_SPACE]),
                frameDelta * cameraSpeed * (-1. * (double)Event::keyHold[GLFW_KEY_S] + 1. * (double)Event::keyHold[GLFW_KEY_W])
            );

            if (Event::mouseButtonPressed[GLFW_MOUSE_BUTTON_LEFT]) {
                Event::cursolLocked = !Event::cursolLocked;
            }

            Event::updateCursor(window);

            cursorPosition.x = (float)Event::mousePosX / (float)Event::winWidth;
            cursorPosition.y = 1.f - (float)Event::mousePosY / (float)Event::winHeight;

            if (Event::keyPressed[GLFW_KEY_F1]) {
                makeScreenshot(pipeline, uniformParameters, finalShader, screenshotWidth, screenshotHeight, instancePath);
            } else {
                pipeline.cycleStep(uniformParameters);
                pipeline.finalDraw(finalShader);
            }

            glfwSwapBuffers(window);
            frameDeltaMin = glfwGetTime() - frameTime;
        }

        if (time - infoTime >= 1. / infoRate) {
            infoTime = time;

            if (logFPS) {
                logger.logMessage(Logger::INFO, "FPS (current / lock / max):  " + to_string((int)(1. / frameDelta)) +
                    " / " + to_string((int)(frameRate)) +
                    " / " + to_string((int)(1. / frameDeltaMin)));
            }
        }
    }
    
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}