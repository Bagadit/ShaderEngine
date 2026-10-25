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
        size_t texBufferOutID{ size_t(-1) };
        array<size_t, 8> texBurfferInIDs{ size_t(-1), size_t(-1), size_t(-1), size_t(-1), size_t(-1), size_t(-1), size_t(-1), size_t(-1) };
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

    GLint tryToGetConstant(json& subConfig, unordered_map<string, GLint>& constantsMap, const string& name, GLint defaultValue, const string warnDisplayName);

    void loadShaderFiles(vector<PipelineShaderNode>& shaderNodes, const string& shaderNodesNaming);

    void setNodesTextures(vector<PipelineShaderNode>& shaderNodes);
    void setNodesParameters(vector<PipelineShaderNode>& shaderNodes, const UniformFloatMap& parameters);
    void runNodes(vector<PipelineShaderNode>& shaderNodes);

    void loadMap(const string& mapPath, unordered_map<string, GLint>& targetMap);

public:
    inline static Logger logger{"Pipeline"};

    ShadersPipeline(const string& instancePath, const string& pipelineConfigName);

    void loadConfig(const string& configPath);

    void loadMaps();

    void initTexBuffers();

    void loadShaderFiles();
    void loadTextureFiles();

    void setNodesTextures();

    void oneShotStep(const UniformFloatMap& parameters);
    void cycleStep(const UniformFloatMap& parameters);
    void finalDraw(const Shader& shader);

    void destroyShaders();
    void destroyAll();

    ~ShadersPipeline();
};

#endif