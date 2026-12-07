#ifndef SHADERS_PIPELINE_CONTROLLER
#define SHADERS_PIPELINE_CONTROLLER

#include <vector>
#include <array>
#include <string>
#include <functional>
#include <unordered_map>
#include <json.hpp>

#include "..\..\graphics\shaderLoader.hpp"
#include "..\..\graphics\textureController.hpp"
#include "..\..\graphics\meshController.hpp"
#include "..\..\input\eventController.hpp"
#include "..\..\utils\logger.hpp"

using std::array, std::vector, std::string, std::to_string, std::unordered_map;
using nlohmann::json;

typedef unordered_map<string, std::function<float(int)>> UniformFloatMap;

class ShadersPipeline {
private:
    struct PipelineShaderNode {
        Shader shader;
        size_t texBufferOutID{ static_cast<size_t>(-1) };
        array<size_t, 16> texBurfferInIDs;
        array<string, 16> uniformParameters;
    };

    struct PiplineTexBuffer {
        float windowScale{ -1.f };
        Texture texture;
        string name;
    };

    unordered_map<string, GLint> texFiltersMap;
    unordered_map<string, GLint> texWrapsMap;

    unordered_map<string, GLint> texFormatsMap;
    unordered_map<string, GLint> texTypesMap;
    unordered_map<string, GLint> texInternalFormatsMap;

    GLuint frameBuffer;

    vector<PipelineShaderNode> oneShotNodes;
    vector<PipelineShaderNode> cycleNodes;

    vector<PiplineTexBuffer> texBuffers;
    unordered_map<string, size_t> texBuffersIdMap;
    size_t finalTexBufferID;

    Mesh canvas;

    string instancePath;

    json config;

    //get OpenGL constant by name string from hash map, if constant with given name does not exist - return default value and print warning
    GLint tryToGetConstant(json& subConfig, unordered_map<string, GLint>& constantsMap, const string& name, GLint defaultValue, const string warnDisplayName);

    //load and compile specific shaders flow from files
    void loadShaderFiles(vector<PipelineShaderNode>& shaderNodes, const string& shaderNodesNaming);

    //set input (and output?) textures attachment to specific shaders flow
    void setNodesTextures(vector<PipelineShaderNode>& shaderNodes);
    //set (or transmit?) uniform parameters attachment to shaders
    void setNodesParameters(vector<PipelineShaderNode>& shaderNodes, const UniformFloatMap& parameters);
    //execute shaders from given vactor one-by-one
    void runNodes(vector<PipelineShaderNode>& shaderNodes);

    //load OpenGL constants map from file
    void loadMap(const string& mapPath, unordered_map<string, GLint>& targetMap);

public:
    inline static Logger logger{"Pipeline"};

    // target render resolution
    int renderResolutionWidth{}, renderResolutionHeight{};

    //load and set all of pipeline data
    ShadersPipeline(const string& instancePath, const string& pipelineConfigName);

    //load (and set?) only(?) config provided data
    void loadConfig(const string& configPath);

    //load all required canstants maps
    void loadMaps();

    //texture buffers parameters initializetion
    void initTexBuffers();

    //load and compile all shaders from files
    void loadShaderFiles();
    //load texture files to requesting texture buffers
    void loadTextureFiles();

    //set input (and output?) textures attachment to all shaders
    void setNodesTextures();

    //execute one-shot shaders flow
    void oneShotStep(const UniformFloatMap& parameters);
    //execute cycle shaders flow
    void cycleStep(const UniformFloatMap& parameters);
    //render final texture buffer to the main render buffer
    void finalDraw(const Shader& shader);

    void destroyShaders();
    void destroyAll();

    ~ShadersPipeline();
};

#endif
