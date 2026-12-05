#include "shadersPipelineController.hpp"

#include <fstream>

ShadersPipeline::ShadersPipeline(const string& instancePath, const string& pipelineConfigName) {
    this->instancePath = instancePath;
    glGenFramebuffers(1, &frameBuffer);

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

    canvas = Mesh(canvasVertices, 4, 4, canvasIndices, 6);
    canvas.setAttribPointer(0, 2, 0);
    canvas.setAttribPointer(1, 2, 2);

    loadMaps();

    loadConfig(instancePath + pipelineConfigName);
}

void ShadersPipeline::loadConfig(const string& configPath) {
    logger.logMessage(Logger::INFO, "Openning pipeline config file");

    std::ifstream configFile(configPath, std::ios::in);
    if (configFile.is_open()) {
        try{
            logger.logMessage(Logger::INFO, "Parsing pipeline config file");
            config = json::parse(configFile);

            initTexBuffers();
            loadShaderFiles();
            loadTextureFiles();
            setNodesTextures();

            if (config["finalTexBuffer"].is_string()) {
                string buffer = config["finalTexBuffer"];
                if (texBuffersIdMap.contains(buffer)) {
                    finalTexBufferID = texBuffersIdMap[buffer];
                } else {
                    finalTexBufferID = 0;
                    logger.logMessage(Logger::WARNING, "finalTexBuffer \"" + buffer + "\" not found");
                }
            } else {
                finalTexBufferID = size_t(-1);
                logger.logMessage(Logger::WARNING, "finalTexBuffer not found or is not a string");
            }
        } catch(nlohmann::json_abi_v3_12_0::detail::parse_error) {
            logger.logMessage(Logger::ERROR, "Pipeline config file parse error");
        }
        configFile.close();
    } else {
        logger.logMessage(Logger::ERROR, "Pipeline config file \"" + configPath + "\" not openned");
    }
}

void ShadersPipeline::loadMap(const string& mapPath, unordered_map<string, GLint>& targetMap) {
    logger.logMessage(Logger::INFO, "Loading map file: " + mapPath);

    targetMap.clear();

    std::fstream mapFile(mapPath, std::ios::in);
    if (mapFile.is_open()) {
        string name;
        string idStr;
        while (!mapFile.eof()) {
            mapFile >> name >> idStr;
            GLint id{};
            try {
                id = std::stoul(idStr, nullptr, 16);
                if (targetMap.contains(name)) {
                    logger.logMessage(Logger::WARNING, "Map file \"" + mapPath + "\" : constant \"" + name + "\" - double definition detected");
                }
                targetMap[name] = id;
            } catch (std::invalid_argument) {
                logger.logMessage(Logger::WARNING, "Map file \"" + mapPath + "\" : constant \"" + name + "\" has invalid argument");
            }
        }
    } else {
        logger.logMessage(Logger::ERROR, "Map file \"" + mapPath + "\" not openned");
    }
}

void ShadersPipeline::loadMaps() {
    logger.logMessage(Logger::INFOI, "Making constants maps");

    loadMap("resources\\openGLMaps\\texWrap.txt", texWrapsMap);
    loadMap("resources\\openGLMaps\\texFilter.txt", texFiltersMap);

    loadMap("resources\\openGLMaps\\texType.txt", texTypesMap);
    loadMap("resources\\openGLMaps\\texFormat.txt", texFormatsMap);
    loadMap("resources\\openGLMaps\\texInternalFormat.txt", texInternalFormatsMap);
}

GLint ShadersPipeline::tryToGetConstant(json& subConfig, unordered_map<string, GLint>& constantsMap, const string& name, GLint defaultValue, const string warnDisplayName) {
    GLint value = defaultValue;
    if (subConfig[name].is_string()) {
        if (constantsMap.contains(subConfig[name])) {
            value = constantsMap.at(subConfig[name]);
        } else {
            logger.logMessage(Logger::WARNING, "texBuffer \"" + warnDisplayName + "\" : " + name + " is wrong, setted by default");
        }
    }
    return value;
}

void ShadersPipeline::initTexBuffers() {
    logger.logMessage(Logger::INFO, "Initializing texBuffers");

    if (config["texBuffers"].is_array()) {
        texBuffers.clear();
        texBuffersIdMap.clear();

        for (size_t id{}; id < config["texBuffers"].size(); id++) {
            auto& bufferConfig = config["texBuffers"][id];

            string texName;
            if (bufferConfig["name"].is_string()) {
                texName = bufferConfig["name"];
            } else {
                texName = to_string(id);
                logger.logMessage(Logger::WARNING, "texBuffers[" + to_string(id) + "] does not have name, setted by default");
            }
            texBuffersIdMap[texName] = id;

            GLint minFilter{ GL_LINEAR }, magFilter{ GL_LINEAR };
            minFilter = tryToGetConstant(bufferConfig, texFiltersMap, "minFilter", GL_LINEAR, texName);
            magFilter = tryToGetConstant(bufferConfig, texFiltersMap, "magFilter", GL_LINEAR, texName);

            GLint texWrapS{ GL_CLAMP_TO_BORDER }, texWrapT{ GL_CLAMP_TO_BORDER };
            texWrapS = tryToGetConstant(bufferConfig, texWrapsMap, "texWrapS", GL_CLAMP_TO_BORDER, texName);
            texWrapT = tryToGetConstant(bufferConfig, texWrapsMap, "texWrapT", GL_CLAMP_TO_BORDER, texName);

            texBuffers.emplace_back(-1.f, Texture(minFilter, magFilter, texWrapS, texWrapT), texName);

            bool isScrScale = bufferConfig["screenScale"].is_number();
            if (isScrScale) {
                texBuffers[id].windowScale = bufferConfig["screenScale"];
            }
            bool isWidth = bufferConfig["width"].is_number();
            if (isWidth) {
                texBuffers[id].texture.width = bufferConfig["width"];
            }
            bool isHeight = bufferConfig["height"].is_number();
            if (isHeight) {
                texBuffers[id].texture.height = bufferConfig["height"];
            }

            if (!isScrScale && (!isWidth || !isHeight) && !bufferConfig["texturePath"].is_string()) {
                texBuffers[id].windowScale = 1.f;
                logger.logMessage(Logger::WARNING, "texBuffers[" + to_string(id) + "] \"" + texName +
                    "\" does not have screenScale or texturePath or width and height, screenScale setted by default");
            }
        }
    } else {
        logger.logMessage(Logger::ERROR, "texBuffers not found or is not an array");
    }
}

void ShadersPipeline::loadShaderFiles(vector<PipelineShaderNode>& shaderNodes, const string& shaderNodesNaming) {
    if (config[shaderNodesNaming].is_array()) {
        shaderNodes.clear();

        for (size_t id{}; id < config[shaderNodesNaming].size(); id++) {
            auto& nodeConfig = config[shaderNodesNaming][id];

            shaderNodes.emplace_back();
            for (auto& id : shaderNodes.back().texBurfferInIDs) {
                id = static_cast<size_t>(-1);
            }

            string vertPath{}, fragPath{};

            if (nodeConfig["vertPath"].is_string()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading vertPath");
                vertPath = nodeConfig["vertPath"];
            } else {
                logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : vertPath not found or is not a string");
            }

            if (nodeConfig["fragPath"].is_string()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading fragPath");
                fragPath = nodeConfig["fragPath"];
            } else {
                logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : fragPath not found or is not a string");
            }

            if (vertPath.empty() || fragPath.empty()) {
                continue;
            }

            vertPath = instancePath + vertPath;
            fragPath = instancePath + fragPath;

            shaderNodes[id].shader.attachCompile(vertPath.c_str(), GL_VERTEX_SHADER);
            shaderNodes[id].shader.attachCompile(fragPath.c_str(), GL_FRAGMENT_SHADER);
            shaderNodes[id].shader.link();

            if (nodeConfig["texBuffersIn"].is_array()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading texBuffersIn");

                for (size_t i{}; i < nodeConfig["texBuffersIn"].size(); i++) {
                    if (i >= shaderNodes[id].texBurfferInIDs.size()) {
                        logger.logMessage(Logger::WARNING, shaderNodesNaming + "[" + to_string(id) + "] : texBuffersIn reached max size: " + to_string(shaderNodes[id].texBurfferInIDs.size()));
                        break;
                    }

                    if (nodeConfig["texBuffersIn"][i].is_string()) {
                        string texBufferIn = nodeConfig["texBuffersIn"][i];

                        if (texBuffersIdMap.contains(texBufferIn)) {
                            shaderNodes[id].texBurfferInIDs[i] = texBuffersIdMap[texBufferIn];
                        } else {
                            logger.logMessage(Logger::WARNING, shaderNodesNaming + "[" + to_string(id) + "] : texBufferIn \"" + texBufferIn + "\" not found");
                        }
                    } else {
                        logger.logMessage(Logger::WARNING, shaderNodesNaming + "[" + to_string(id) + "] : texBuffersIn[" + to_string(i) + "] is not a string");
                    }
                }
            } else {
                logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : texBuffersIn not found or is not an array");
            }

            if (nodeConfig["texBufferOut"].is_string()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading texBufferOut");

                string texBufferOut = nodeConfig["texBufferOut"];

                if (texBuffersIdMap.contains(texBufferOut)) {
                    shaderNodes[id].texBufferOutID = texBuffersIdMap[texBufferOut];
                } else {
                    logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : texBufferOut \"" + texBufferOut + "\" not found");
                }
            } else {
                logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : texBufferOut not found or is not a string");
            }

            if (nodeConfig["uniformParameters"].is_array()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading uniformParameters");

                for (size_t i{}; i < nodeConfig["uniformParameters"].size(); i++) {
                    if (i >= shaderNodes[id].uniformParameters.size()) {
                        logger.logMessage(Logger::WARNING, shaderNodesNaming + "[" + to_string(id) + "] : uniformParameters reached max size: " +
                            to_string(shaderNodes[id].uniformParameters.size()));
                        break;
                    }

                    if (nodeConfig["uniformParameters"][i].is_string()) {
                        shaderNodes[id].uniformParameters[i] = nodeConfig["uniformParameters"][i];
                    } else {
                        logger.logMessage(Logger::WARNING, shaderNodesNaming + "[" + to_string(id) + "] : uniformParameters[" + to_string(i) + "] is not a string");
                    }
                }
            } else {
                if (!nodeConfig["uniformParameters"].is_null()) {
                    logger.logMessage(Logger::WARNING, shaderNodesNaming + "[" + to_string(id) + "] : uniformParameters is not an array");
                } else {
                    logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : uniformParameters not cpecified");
                }
            }
        }
    } else {
        logger.logMessage(Logger::ERROR, shaderNodesNaming + " not found or is not an array");
    }
}

void ShadersPipeline::loadShaderFiles() {
    logger.logMessage(Logger::INFOI, "Loading oneShot shader files");
    loadShaderFiles(oneShotNodes, "oneShotShaders");

    logger.logMessage(Logger::INFOI, "Loading cycle shader files");
    loadShaderFiles(cycleNodes, "cycleShaders");
}

void ShadersPipeline::setNodesTextures(vector<PipelineShaderNode>& shaderNodes) {
    for (size_t id{}; id < shaderNodes.size(); id++) {
        for (size_t i{}; i < shaderNodes[id].texBurfferInIDs.size(); i++) {
            size_t bufferID = shaderNodes[id].texBurfferInIDs[i];

            if (bufferID < texBuffers.size()) {
                shaderNodes[id].shader.setInt(texBuffers[bufferID].name.c_str(), i);
            }
        }
    }
}

void ShadersPipeline::setNodesTextures() {
    logger.logMessage(Logger::INFOI, "Setting oneShot shader nodes");
    setNodesTextures(oneShotNodes);

    logger.logMessage(Logger::INFOI, "Setting cycle shader nodes");
    setNodesTextures(cycleNodes);
}

void ShadersPipeline::loadTextureFiles() {
    logger.logMessage(Logger::INFOI, "Loading texture files");

    if (config["texBuffers"].is_array()) {
        for (size_t id{}; id < texBuffers.size(); id++) {
            auto& bufferConfig = config["texBuffers"][id];

            GLint format = tryToGetConstant(bufferConfig, texFormatsMap, "fileFormat", 0, texBuffers[id].name);
            GLint internalFormat = tryToGetConstant(bufferConfig, texInternalFormatsMap, "internalFormat", GL_RGBA, texBuffers[id].name);

            texBuffers[id].texture.type = tryToGetConstant(bufferConfig, texTypesMap, "type", GL_UNSIGNED_BYTE, texBuffers[id].name);

            if (bufferConfig["texturePath"].is_string()) {
                string filePath = bufferConfig["texturePath"];
                filePath = instancePath + filePath;
                if (format > 0) {
                    texBuffers[id].texture.makeFromFile(filePath.c_str(), format, internalFormat);
                } else {
                    texBuffers[id].texture.makeFromFileAuto(filePath.c_str(), internalFormat);
                }
            } else {
                if (format > 0) {
                    texBuffers[id].texture.format = format;
                } else {
                    texBuffers[id].texture.format = GL_RGBA;
                }
                texBuffers[id].texture.internalFormat = internalFormat;
                texBuffers[id].texture.load();
            }
        }
    } else {
        logger.logMessage(Logger::ERROR, "texBuffers not found or is not an array");
    }
}

void ShadersPipeline::setNodesParameters(vector<PipelineShaderNode>& shaderNodes, const UniformFloatMap& parameters) {
    for (const auto& shaderNode : shaderNodes) {
        for (const auto& parameter : shaderNode.uniformParameters) {
            if (!parameter.empty()) {
                string paramName;
                int dims{ 1 };
                if (parameter[0] >= 'A' && parameter[0] <= 'Z' || parameter[0] >= 'a' && parameter[0] <= 'z' || parameter[0] == '_') {
                    paramName = parameter;
                } else {
                    size_t p = parameter.find('#');
                    paramName = parameter.substr(1, p - 1);
                    if (p < parameter.size()) {
                        try {
                            dims = std::stoi(parameter.substr(p + 1));
                        } catch (std::invalid_argument) {
                            logger.logMessage(Logger::ERROR, "Parameter " + parameter + " has invalid dimensions number");
                            exit(-1);
                        }
                    }
                }

                if (parameters.contains(parameter)) {
                    switch (dims) {
                        case 1: shaderNode.shader.setFloat(paramName.c_str(), parameters.at(parameter)(0)); break;
                        case 2: shaderNode.shader.setVec2f(paramName.c_str(), {
                            parameters.at(parameter)(0),
                            parameters.at(parameter)(1)
                        }); break;
                        case 3: shaderNode.shader.setVec3f(paramName.c_str(), {
                            parameters.at(parameter)(0),
                            parameters.at(parameter)(1),
                            parameters.at(parameter)(2)
                        }); break;
                    }
                } else {
                    logger.logMessage(Logger::ERROR, "Parameter " + parameter + " not found");

                    std::cout << "There are all available parameters:\n";
                    for (auto it{ parameters.begin() }; it != parameters.end(); it++) {
                        std::cout << it->first << '\n';
                    }
                    exit(-1);
                }
            }
        }
    }
}

void ShadersPipeline::runNodes(vector<PipelineShaderNode>& shaderNodes) {
    GLint lastUsedFBO;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &lastUsedFBO);

    for (size_t id{}; id < shaderNodes.size(); id++) {
        size_t bufferOutID = shaderNodes[id].texBufferOutID;

        if (bufferOutID < texBuffers.size()) {
            float wScale = texBuffers[bufferOutID].windowScale;
            bool isImage = config["texBuffers"][bufferOutID]["texturePath"].is_string();
            if (wScale > 0.f && !isImage) {
                if (renderResolutionWidth > 0 && renderResolutionHeight > 0) {
                    texBuffers[bufferOutID].texture.width = (GLsizei)(wScale * (float)renderResolutionWidth);
                    texBuffers[bufferOutID].texture.height = (GLsizei)(wScale * (float)renderResolutionHeight);
                } else {
                    texBuffers[bufferOutID].texture.width = (GLsizei)(wScale * (float)Event::winWidth);
                    texBuffers[bufferOutID].texture.height = (GLsizei)(wScale * (float)Event::winHeight);
                }
                texBuffers[bufferOutID].texture.load();
            }

            glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texBuffers[bufferOutID].texture.getID(), 0);

            glViewport(0, 0, texBuffers[bufferOutID].texture.width, texBuffers[bufferOutID].texture.height);

            for (size_t i{}; i < shaderNodes[id].texBurfferInIDs.size(); i++) {
                size_t bufferInID = shaderNodes[id].texBurfferInIDs[i];

                if (bufferInID < texBuffers.size()) {
                    texBuffers[bufferInID].texture.bind(i);
                }
            }

            canvas.draw(&shaderNodes[id].shader);

            GLint minFilter = texBuffers[bufferOutID].texture.minFilter;
            if (minFilter == GL_NEAREST_MIPMAP_NEAREST ||
                minFilter == GL_LINEAR_MIPMAP_NEAREST ||
                minFilter == GL_NEAREST_MIPMAP_LINEAR ||
                minFilter == GL_LINEAR_MIPMAP_LINEAR) {
                
                texBuffers[bufferOutID].texture.genMipmap();
            }

        } else {
            logger.logMessage(Logger::ERROR, "Shader[" + to_string(id) + "]: wrong texBufferOutID (" + to_string(bufferOutID) + ")");
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, lastUsedFBO);
    glViewport(0, 0, Event::winWidth, Event::winHeight);
}

void ShadersPipeline::oneShotStep(const UniformFloatMap& parameters){
    logger.logMessage(Logger::INFOI, "Running oneShot shader nodes");
    setNodesParameters(oneShotNodes, parameters);
    runNodes(oneShotNodes);
}
void ShadersPipeline::cycleStep(const UniformFloatMap& parameters){
    setNodesParameters(cycleNodes, parameters);
    runNodes(cycleNodes);
}
void ShadersPipeline::finalDraw(const Shader& shader) {
    if (finalTexBufferID < texBuffers.size()) {
        texBuffers[finalTexBufferID].texture.bind(0);
        canvas.draw(&shader);
    }
}

void ShadersPipeline::destroyShaders() {
    oneShotNodes.clear();
    cycleNodes.clear();
}
void ShadersPipeline::destroyAll() {
    destroyShaders();
    texBuffers.clear();
    texBuffersIdMap.clear();
}

ShadersPipeline::~ShadersPipeline() {
    destroyAll();
    glDeleteFramebuffers(1, &frameBuffer);
}