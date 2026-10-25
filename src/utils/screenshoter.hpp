#ifndef SCREENSHOTER_HPP
#define SCREENSHOTER_HPP

#include "..\engine\pipeline\ShadersPipelineController.hpp"

void makeScreenshot(ShadersPipeline& pipeline, const UniformFloatMap& parameters, const Shader& shader, int scrnWidth, int scrnHeight, const string& instancePath);

#endif