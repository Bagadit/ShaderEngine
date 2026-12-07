#include "shadersPipelineController.hpp"

#include <fstream>

ShadersPipeline::ShadersPipeline(const string& instancePath, const string& pipelineConfigName) {
    this->instancePath = instancePath;
    glGenFramebuffers(1, &frameBuffer);

    //make rectangle covers the entire screen (viewport) with uv-coords, which changes from 0.f to 1.f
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
        //try to parse pipeline config file
        try{
            logger.logMessage(Logger::INFO, "Parsing pipeline config file");
            config = json::parse(configFile);

            initTexBuffers();
            loadShaderFiles();
            loadTextureFiles();
            setNodesTextures();

            //try to read final texture buffer, which should render on screen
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
        string name;    //map key is name
        string idStr;    //map value is OpenGL constant
        while (!mapFile.eof()) {
            mapFile >> name >> idStr;    //read name-constant pair
            GLint id{};
            try {
                id = std::stoul(idStr, nullptr, 16);
                if (targetMap.contains(name)) {
                    logger.logMessage(Logger::WARNING, "Map file \"" + mapPath + "\" : constant \"" + name + "\" - double definition detected");
                }
                targetMap[name] = id;    //put pair to hash map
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
            texBuffersIdMap[texName] = id;    //put givenTextureName-textureIdInVector to hash map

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

            //warning if texture buffer resolution not defined by any source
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
            //set input texture ids out of texture buffers vector bounds, which signals that buffer not defined
            for (auto& id : shaderNodes.back().texBurfferInIDs) {
                id = static_cast<size_t>(-1);
            }

            string vertPath{}, fragPath{};

            //read vertex shader file path
            if (nodeConfig["vertPath"].is_string()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading vertPath");
                vertPath = nodeConfig["vertPath"];
            } else {
                logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : vertPath not found or is not a string");
            }

            //read fragment shader file path
            if (nodeConfig["fragPath"].is_string()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading fragPath");
                fragPath = nodeConfig["fragPath"];
            } else {
                logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : fragPath not found or is not a string");
            }

            if (vertPath.empty() || fragPath.empty()) {
                continue;
            }

            //make paths relative to executable file (ShaderEngine.exe)
            vertPath = instancePath + vertPath;
            fragPath = instancePath + fragPath;

            //compile shaders
            shaderNodes[id].shader.attachCompile(vertPath.c_str(), GL_VERTEX_SHADER);
            shaderNodes[id].shader.attachCompile(fragPath.c_str(), GL_FRAGMENT_SHADER);
            shaderNodes[id].shader.link();

            //read input texture buffers
            if (nodeConfig["texBuffersIn"].is_array()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading texBuffersIn");

                for (size_t i{}; i < nodeConfig["texBuffersIn"].size(); i++) {
                    //check if given input texture buffers array size greater then program array size
                    if (i >= shaderNodes[id].texBurfferInIDs.size()) {
                        logger.logMessage(Logger::WARNING, shaderNodesNaming + "[" + to_string(id) + "] : texBuffersIn reached max size: " + to_string(shaderNodes[id].texBurfferInIDs.size()));
                        break;
                    }

                    if (nodeConfig["texBuffersIn"][i].is_string()) {
                        string texBufferIn = nodeConfig["texBuffersIn"][i];

                        //get texture buffer vector id from hash map by name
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

            //read output texture buffer
            if (nodeConfig["texBufferOut"].is_string()) {
                logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : reading texBufferOut");

                string texBufferOut = nodeConfig["texBufferOut"];

                //get texture buffer vector id from hash map by name
                if (texBuffersIdMap.contains(texBufferOut)) {
                    shaderNodes[id].texBufferOutID = texBuffersIdMap[texBufferOut];
                } else {
                    logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : texBufferOut \"" + texBufferOut + "\" not found");
                }
            } else {
                logger.logMessage(Logger::ERROR, shaderNodesNaming + "[" + to_string(id) + "] : texBufferOut not found or is not a string");
            }

            //read list of transmitted uniform parameters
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
                    logger.logMessage(Logger::INFO, shaderNodesNaming + "[" + to_string(id) + "] : uniformParameters not specified");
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
                //texture buffer to shader attachments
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
                //make path relative to executable file (ShaderEngine.exe)
                filePath = instancePath + filePath;
                if (format > 0) {
                    //force format given from config if specified
                    texBuffers[id].texture.makeFromFile(filePath.c_str(), format, internalFormat);
                } else {
                    //set format by texture file if not specified in config
                    texBuffers[id].texture.makeFromFileAuto(filePath.c_str(), internalFormat);
                }
            } else {
                if (format > 0) {
                    texBuffers[id].texture.format = format;
                } else {
                    texBuffers[id].texture.format = GL_RGBA;
                }
                texBuffers[id].texture.internalFormat = internalFormat;
                texBuffers[id].texture.load();    //allocate GPU memory for texture buffer (not only load texture data)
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
                int dims{ 1 };    //1 - float, 2 - vec2, 3 - vec3 (need to add vec4 and matriсes support)
                if (parameter[0] >= 'A' && parameter[0] <= 'Z' || parameter[0] >= 'a' && parameter[0] <= 'z' || parameter[0] == '_') {
                    paramName = parameter;    //placeholder, not finished!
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

                //get actual parameter value and transmit to shader program by name (not optimal, need to transmit parameters by in-shader location)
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
                    //print all engine defined parameters names for help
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
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &lastUsedFBO);    //save currently active frame buffer

    for (size_t id{}; id < shaderNodes.size(); id++) {
        size_t bufferOutID = shaderNodes[id].texBufferOutID;

        if (bufferOutID < texBuffers.size()) {
            float wScale = texBuffers[bufferOutID].windowScale;
            
            bool isImage = config["texBuffers"][bufferOutID]["texturePath"].is_string();
            //check if texture buffer should scale by render (viewport) resolution
            if (wScale > 0.f && !isImage) {
                if (renderResolutionWidth > 0 && renderResolutionHeight > 0) {
                    texBuffers[bufferOutID].texture.width = (GLsizei)(wScale * (float)renderResolutionWidth);
                    texBuffers[bufferOutID].texture.height = (GLsizei)(wScale * (float)renderResolutionHeight);
                } else {
                    texBuffers[bufferOutID].texture.width = (GLsizei)(wScale * (float)Event::winWidth);
                    texBuffers[bufferOutID].texture.height = (GLsizei)(wScale * (float)Event::winHeight);
                }
                //reallocate texture buffer in GPU memory (not optimal, should reallocate only if resolution changed)
                texBuffers[bufferOutID].texture.load();
            }

            //attach output texture buffer for render to it
            glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texBuffers[bufferOutID].texture.getID(), 0);

            glViewport(0, 0, texBuffers[bufferOutID].texture.width, texBuffers[bufferOutID].texture.height);

            //attach input texture buffers
            for (size_t i{}; i < shaderNodes[id].texBurfferInIDs.size(); i++) {
                size_t bufferInID = shaderNodes[id].texBurfferInIDs[i];

                if (bufferInID < texBuffers.size()) {
                    texBuffers[bufferInID].texture.bind(i);
                }
            }

            //invoke render to texture
            canvas.draw(&shaderNodes[id].shader);

            //if output texture buffer uses mipmapping - regenerate mipmaps after updating it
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
    //return to last used framebuffer and standart viewport settings (not safe, need return to last viewport settings)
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
