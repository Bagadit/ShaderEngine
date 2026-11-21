# ShaderEngine
Simple program, thats compile chosen shaders with specific configurations. The idea largely corresponds to shadertoy.com platform, but offline and with my own features (like free camera support).
## Application structure 
Application consists of single an .exe file and a resources folder that must be located in the same directory. In resources folder there are three folders: openGLMaps, that contains remaps for openGL constants; commonShaders contains basic shaders for output specified buffer to screen; instances contains independent shader packs, only one instance can be running at a time.
### Instance structure
Every instance must contain instanceConfig.json and pipelineConfig.json. Optionaly it can contain shader files (supported vertex and fragment shaders) and textures in standart image formats (tested on .png and .jpg formats).\
\
**instanceConfig.json** describes basic properties for instance like in axample below:
```json
{
    "fullscreen": false,
    "borderless": false,
    "width": 1280,
    "height": 720,
    "screenshotWidth": 1920,
    "screenshotHeight": 1080,
    "frameRate": 165.0,
    "infoRate": 0.5,
    "logFPS": true
}
```
**"fullscreen"** enaibles or disables glfw fullscreen mode (not recomended).\
**"borderless"** enaibles or disables glfw borderless window mode (similar to fullscreen, but more convinient for windows switching).\
**"width"** and **"height"** sets window size for not fullscreen or borderless mode.\
**"screenshotWidth"** and **"screenshotHeight"** sets screenshot render resolution.\
**"frameRate"** limits max FPS.\
**"infoRate"** sets frequency of logging to console.\
**"logFPS"** enaibles or disables current frame rate logging.\
\
**pipelineConfig.json** describes how application should manage shaders and texture buffers. The basic file structure is presented below:
```json
{
    "texBuffers":
    [
        "list of texture buffers"
    ],
    "finalTexBuffer": "tex buffer to render on screen",

    "oneShotShaders":
    [
        "list of shaders, that executes ones at application runs"
    ],
    "cycleShaders":
    [
        "list of shaders, that executes every frame"
    ]
}
```
Texture buffers stores textures in GPU memory. Every texture buffer defines in texBuffers by following structure:
```json
{
    "name": "texBufferName",

    "texturePath": "textures\\texture.png",

    "screenScale": 1.0,
    "width": 1024,
    "height": 1024,

    "magFilter": "LINEAR",
    "minFilter": "LINEAR_MIPMAP_LINEAR",

    "texWrapS": "CLAMP_TO_EDGE",
    "texWrapT": "CLAMP_TO_EDGE",

    "internalFormat": "RGB32F",
    "fileFormat": "RGB",
    "type": "UNSIGNED_BYTE"
}
```
**"name"** sets name to texture buffer to call this texture in config file or shader code.\
**"texturePath"** optional (**"width"** and **"height"** or **"screenScale"** required if not specified), sets relative file path in instance folder to be load into buffer. Also sets buffer size to image file resolution.\
**"screenScale"** optional (**"width"** and **"height"** or **"texturePath"** required if not specified), sets partition of buffer size by current render resolution (if setted to 1.0 buffer size will equal to to window size or screenshot resolution when screenshot is triggered).\
**"width"** and **"height"** optional (**"screenScale"** or **"texturePath"** required if not specified), sets constant size for buffer.\
**"magFilter"** optional (setting to "LINEAR" by default), sets openGL texture near filtering mode (see texFilter.txt in openGLMaps folder for valid constants names).\
**"minFilter"** optional (setting to "LINEAR" by default), sets openGL texture far filtering mode (see texFilter.txt in openGLMaps folder for valid constants names).\
**"texWrapS"** optional (setting to "CLAMP_TO_BORDER" by default), sets openGL texture horisontal wrapping (see texWrap.txt in openGLMaps folder for valid constants names).\
**"texWrapT"** optional (setting to "CLAMP_TO_BORDER" by default), sets openGL texture vertical wrapping (see texWrap.txt in openGLMaps folder for valid constants names).\
**"internalFormat"** optional (setting to "RGBA" by default), sets openGL texture internal format (see texInternalFormat.txt in openGLMaps folder for valid constants names).\
**"fileFormat"** optional (setting to "internalFormat" value or to loadable file format (if "texturePath" is specified) by default), sets openGL loadable texture file format (see texFormat.txt in openGLMaps folder for valid constants names).\
**"type"** optional (setting to "UNSIGNED_BYTE" by default), sets openGL texture data type used loadable in file (see texType.txt in openGLMaps folder for valid constants names).\
All of constants in configuration represents openGL constants as GL_"name in config" (for example: "magFilter": "LINEAR" sets openGL mag filter to GL_LINEAR).
