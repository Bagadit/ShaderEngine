#include "screenshoter.hpp"

//#include <fstream>
//#include "..\graphics\textureController.hpp"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define __STDC_LIB_EXT1__
#include "stb_image_write.h"

void makeScreenshot(ShadersPipeline& pipeline, const UniformFloatMap& parameters, const Shader& shader, int scrnWidth, int scrnHeight, float superRes, const string& instancePath) {
    Logger logger{ "Screenshoter" };

#ifdef DEBUG
    logger.setMesTypeEnaible(Logger::DEBUG0, true);
#endif

    auto now = std::chrono::system_clock::now();
    std::time_t now_time_t = std::chrono::system_clock::to_time_t(now);
    std::tm* now_tm = std::localtime(&now_time_t);

    std::stringstream namingTimeStream;
    namingTimeStream << std::put_time(now_tm, "%Y-%m-%d--%H-%M-%S");
    string screenshotsDir = "screenshots";
    string screenshotPath = instancePath + screenshotsDir + "\\" + namingTimeStream.str() + ".png";

    logger.logMessage(Logger::DEBUG0, "Initializing");

    GLint lastUsedFBO;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &lastUsedFBO);

    GLuint frameBuffer;
    glGenFramebuffers(1, &frameBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer);

    Texture scrnTex(GL_NEAREST, GL_NEAREST);
    scrnTex.format = GL_RGB;
    scrnTex.internalFormat = GL_RGB;
    scrnTex.load(0, scrnWidth, scrnHeight);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, scrnTex.getID(), 0);
    glViewport(0, 0, scrnWidth, scrnHeight);
    glClear(GL_COLOR_BUFFER_BIT);

    int winWidthSave = Event::winWidth;
    int winHeightSave = Event::winHeight;

    int renderWidthSave = pipeline.renderResolutionWidth;
    int renderHeightSave = pipeline.renderResolutionHeight;

    Event::winWidth = scrnWidth;
    Event::winHeight = scrnHeight;

    pipeline.renderResolutionWidth = (int)((float)scrnWidth * superRes);
    pipeline.renderResolutionHeight = (int)((float)scrnHeight * superRes);

    logger.logMessage(Logger::INFOI, "Rendering screenshot " + std::to_string(scrnWidth) + "x" + std::to_string(scrnHeight) +
        ", super resolution - x" + std::to_string(superRes));

    pipeline.cycleStep(parameters);
    pipeline.finalDraw(shader);

    logger.logMessage(Logger::DEBUG0, "Reading pixels");

    unsigned char* pixels = new unsigned char[3 * scrnWidth * scrnHeight];
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, scrnWidth, scrnHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels);

    logger.logMessage(Logger::INFOI, "Saving screenshot to " + screenshotPath);

    stbi_flip_vertically_on_write(true);

    if (stbi_write_png(screenshotPath.c_str(), scrnWidth, scrnHeight, 3, pixels, 3 * scrnWidth)) {
        logger.logMessage(Logger::INFOI, "Success");
    } else {
        logger.logMessage(Logger::DEBUG0, "Directory not found, trying to make dir");
        string cmd = "mkdir " + instancePath + screenshotsDir;
        std::system(cmd.c_str());
        
        if (stbi_write_png(screenshotPath.c_str(), scrnWidth, scrnHeight, 3, pixels, 3 * scrnWidth)) {
            logger.logMessage(Logger::INFOI, "Success");
        } else {
            logger.logMessage(Logger::ERROR, "Unable to open file " + screenshotPath);
        }
    }

    delete[] pixels;
    glDeleteFramebuffers(1, &frameBuffer);

    Event::winWidth = winWidthSave;
    Event::winHeight = winHeightSave;

    pipeline.renderResolutionWidth = renderWidthSave;
    pipeline.renderResolutionHeight = renderHeightSave;

    glBindFramebuffer(GL_FRAMEBUFFER, lastUsedFBO);
}