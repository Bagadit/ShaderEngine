# ShaderEngine
A simple program that compiles chosen shaders with specific configurations. This idea largely corresponds to the web platform shadertoy.com, but offline and with my own features (such as free camera support). If you interested how application works - see **Project description** section, if you want run some shaders with application - see **Application description** section.
## Project description
The main idea of this project is a shader pipeline. This pipeline defines how multiple shader programs must runs. All shaders are renders to texture buffers (you can specify, which buffer will drawn on screen as final). Only one output texture buffer can be attached to one shader (because you cannot render different images from one shader), but you can attach multiple input buffers to one shader (this is the same as using textures in shaders). The shaders are subdivided into two groups: one shot shaders, which runs single time at application startup; and cycle shaders, which runs one time every frame. In common way the pipeline is straightforward sequence with branching and merging of image data flow produced and consumed by shaders and stored in texture buffers. But the structure of shader pipeline allows you to reuse image data that was produced on previous frame (Only two limitations is that you cannot use same buffer as source and destination simultaneously by one shader, only with intermediate buffer + shader and you cannot run one shader multiple times per frame). At the moment, the project is not complete, and many more improvements and new features are planned.
## Application description
Application consists of a single .exe file and a resources folder which must be located in the same directory. In resources folder there are three subfolders: **openGLMaps** contains remaps for OpenGL constants; **commonShaders** contains basic shaders for displaying specified buffer on screen; **instances** contains independent user shader packs; only one instance can be running at a time.
### Running instances
To run the shader instance you should run ShaderEngine.exe with instance name gave as argument (instance name is name of specific folder in instances directory), or if you do not specify argument the application will ask you in runtime. To shortcut argument passing you can write a simple batch file, that runs application with argument from current instance folder. When instance is running there some controls:
- **Esc** - close application;
- **R** - restart *one shot shaders*;
- **LShift+R** - reload texture files and restart *one shot shaders*;
- **Alt+LShift+R** - reload and recompile all shaders, reload texture files and restart *one shot shaders*;
- **Left Mouse Button** - switch on/off free camera mode (in this mode cursor disappears and locks in center and you can rotate camera by mouse moving);
- **Right Mouse Button** - rotate camera by mouse moving without entering free camera mode; *
- **W/S** - move free camera forward/backward; *
- **A/D** - move free camera left/right; *
- **Space/LCtrl** - move free camera up/down; *
- **Mouse Scroll up/down** - increase/decrease camera moving speed (x1.5 per line); *
- **Mouse moving** - in free camera mode overview (yaw and pitch); *
- **Up/Dow** - rotate camera Up/Down (pitch); *
- **Left/Right** - rotate camera left/right (yaw); *
- **Q/E** - camera tilt; *
- **PageUp/PageDown** - decrease/increase camera angle of view (x2 per second); *
- **I/K** - plane move up/down; *
- **J/L** - plane move left/right; *
- **comma/period ("<"/">" symbols)** - slow down / speed up time (x2 per press); *
- **numpad / and numpad \*** - decrease/increase scale parameter; *
- **numpad - and numpad +** - decrease/increase shift parameter; *
- **F1** - make screenshot (this will rerun all pipeline with screenshot own resolution).

\* The most of controls does not influence application by default, but changes shaders uniform parameters (see **Available uniform variables** section).
### Configuration guide
Every instance must contain **instanceConfig.json** and **pipelineConfig.json**. Also it should contain shader files (now only vertex and fragment shaders supported). Optionally you can add other files like textures in standard image formats (the application loader tested on .png and .jpg formats, but other formats which stb_image.h supports application should support too).\
\
The config file "**instanceConfig.json**" defines basic properties for instance like in example below:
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
- **"fullscreen"** enables or disables a glfw fullscreen mode (takes full control of primary monitor, not recommended).
- **"borderless"** enables or disables a glfw borderless window mode (similar to fullscreen, but more convenient for windows switching).
- **"width"** and **"height"** defines the window size for none fullscreen or borderless mode.
- **"screenshotWidth"** and **"screenshotHeight"** defines a screenshot render resolution.
- **"frameRate"** defines the max limit for frame rate (FPS).
- **"infoRate"** defines the frequency of periodic console logging.
- **"logFPS"** enables or disables the current frame rate logging.

if **"fullscreen"** or **"borderless"** mode is enabled then **"width"** and **"height"** sets automatically by primary monitor resolution. The order of parameters in presented block does not matter.\
\
Pipeline config file "**pipelineConfig.json**" describes how the application should manage shaders and texture buffers. The basic file structure is presented below:
```json
{
    "texBuffers":
    [
        "list of texture buffers"
    ],
    "finalTexBuffer": "texture buffer to render on screen",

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
The order of parameters in presented block does not matter.\
\
*Texture buffers* stores textures in GPU memory. Every *texture buffer* defined in **texBuffers** array by following structure:
```json
{
    "name": "someExitingTexture",

    "texturePath": "textures\\texture.png",

    "screenScale": 1.0,
    "width": 1024,
    "height": 1024,

    "magFilter": "LINEAR",
    "minFilter": "LINEAR_MIPMAP_LINEAR",

    "texWrapS": "MIRRORED_REPEAT",
    "texWrapT": "CLAMP_TO_EDGE",

    "internalFormat": "RGB16F",
    "fileFormat": "RGB",
    "type": "UNSIGNED_BYTE"
}
```
- **"name"** defines name of texture buffer for calling this texture in config file or shader code.
- **"texturePath"** optional (**"width"** and **"height"** or **"screenScale"** required if not specified), defines the relative file path in the instance folder to load this into buffer. Also sets buffer size to image file resolution.
- **"screenScale"** optional (**"width"** and **"height"** or **"texturePath"** required if not specified), defines the partition of buffer size by current rendering resolution (for example: if setted to 1.0 - buffer size will be equal to to window size or screenshot resolution when screenshot is triggered).
- **"width"** and **"height"** optional (**"screenScale"** or **"texturePath"** required if not specified), defines constant size for buffer.
- **"magFilter"** optional (sets to "LINEAR" by default), defines an OpenGL texture upscale filtering mode (see texFilter.txt in openGLMaps folder for valid constants names).
- **"minFilter"** optional (sets to "LINEAR" by default), defines an OpenGL texture downscale filtering mode (see texFilter.txt in openGLMaps folder for valid constants names).
- **"texWrapS"** optional (sets to "CLAMP_TO_BORDER" by default), defines an OpenGL texture horizontal wrapping (see texWrap.txt in openGLMaps folder for valid constants names).
- **"texWrapT"** optional (sets to "CLAMP_TO_BORDER" by default), defines an OpenGL texture vertical wrapping (see texWrap.txt in openGLMaps folder for valid constants names).
- **"internalFormat"** optional (sets to "RGBA" by default), defines an OpenGL texture internal format (see texInternalFormat.txt in openGLMaps folder for valid constants names).
- **"fileFormat"** optional (sets to "internalFormat" value or to loadable file format if "texturePath" is specified by default), defines an OpenGL loadable texture file format (see texFormat.txt in openGLMaps folder for valid constants names).
- **"type"** optional (sets to "UNSIGNED_BYTE" by default), defines an OpenGL texture data type which uses in loadable file (see texType.txt in openGLMaps folder for valid constants names).

All of constants in configuration represents OpenGL constants without "GL_" prefix (for example: "magFilter": "LINEAR" defines OpenGL mag filter as GL_LINEAR). The order of parameters in presented block does not matter.\
\
**"finalTexBuffer"** defines texture buffer name that should be displayed on screen.\
\
*One shot shaders* executes ones at application starts before *cycle shaders*. This shaders convenient for textures generation for example. There an abstract example of *one shot shader* which do some staff with two images and generate another texture:
```json
{
    "vertPath": "commonVertexPart.vert",
    "fragPath": "oneShotShaders\\textureMaker.frag",
    "texBuffersIn": ["image1", "image2"],
    "texBufferOut": "someExitingTexture"
    "uniformParameters": ["@width", "@height"]
}
```
- **"vertPath"** defines a path to vertex shader.
- **"fragPath"** defines a path to fragment shader.
- **"texBuffersIn"** defines a list of *textue buffers*, which should be accessible from shader.
- **"texBufferOut"** defines a *texture buffer* where shader will render to.
- **"uniformParameters"** defines a list of *uniform variables*, which should be transmitted to shader (more about available *uniform variables* later).

You can can attach up to 8 input *texture buffers* to each shader and you should attach one and only one output *texture buffer*. Shader can use input textures as defined in your shader program and it will render image to output texture. You can attach up to 16 uniform variables from list below:
- "List of variables names"

The definition and properties of *cycle shaders* is similar to *one shot shaders*.\
\
Application running sequence:
1. The shader files loads.
2. The shader programs compiles.
3. The texture files loads (if any *texture buffer* **"texturePath"** is specified).
4. The *one shot shaders* runs in sequence as ordered in **"oneShotShaders"** array.
5. The *cycle shaders* runs in sequence as ordered in **"cycleShaders"** array.
6. Repeating step 5 every frame.

### Available uniform variables
- **"@width"** - current render buffer width in pixels (window or screenshot resolution);
- **"@height"** - current render buffer height in pixels (window or screenshot resolution);
- **"@time"** - current time from application startup in seconds (comma (<) - slow down x2, period (>) speed up x2);
- **"@planeOffset#2"** - 2D vector, that offsets by I/K/J/L keys;
- **"@scale"** - additional parameter, that changes logarithmically from 0 to +infinity by **numpad /** and **numpad \*** (default value - 1);
- **"@shift"** - additional parameter, that changes arithmetically from -infinity to +infinity by **numpad -** and **numpad +** (default value - 0);
- **"@scroll"** - mouse wheel scroll position (1 per line);
- **"@cursorPosition#2"** - mouse cursor position in window space (from 0 to 1);
- **"@cameraSpeed"** - current camera speed (Scroll up/down - logarithmic changing);
- **"@cameraFov"** - camera angle of view (PageUp/PageDown - logarithmic changing);
- **"@cameraPosition#3"** - 3D camera position (W/S/A/D/Space/LCtrl);
- **"@cameraForward#3"** - camera view direction vector;
- **"@cameraRight#3"** - camera orthogonal vector, that points to right side of view direction;
- **"@cameraUp#3"** - camera orthogonal vector, that points to top side of view direction;
