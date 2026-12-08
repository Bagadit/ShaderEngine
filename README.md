# ShaderEngine

A simple program that compiles and runs selected shaders with specific configurations. This idea largely corresponds to the web platform shadertoy.com, but works offline and provides my own features (such as free camera support). If you are interested in how the application works, see the **Project description** section. If you want to run some shaders with the application, see the **Application description** section.

## Project description

The main idea of this project is a *shader pipeline*. This pipeline defines how multiple shader programs must run. All shaders render to *texture buffers* (you can specify which buffer will be displayed on screen as the final result). Only one output *texture buffer* can be attached to one shader (because you cannot render different images from one shader), but you can attach multiple input buffers to one shader (this is the same as using textures in shaders).

The shaders are subdivided into two groups: *one-shot shaders*, which run a single time at application startup, and *cycle shaders*, which run once every frame. In general, the pipeline is a straightforward sequence with branching and merging of image data flow produced and consumed by shaders and stored in *texture buffers*.

However, the structure of the *shader pipeline* allows you to reuse image data that was produced on the previous frame. There are only two limitations: you cannot use the same buffer as both the source and destination simultaneously in one shader (only with an intermediate buffer + shader), and you cannot run one shader multiple times per frame.

At the moment, the project is not complete, and many more improvements and new features are planned.

### How to build and run application

To build project from sources on windows you should have installed cmake version 3.20 or above, MinGW gcc (g++ compiler) and make. Use this command:
```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```
to build in release mode. If you want to build project in debug mode just replace `Release` with `Debug` (in debug mode it will run only **DEBUG** instance). This project do not tested on Linux, but it don't use (it seems) windows specific libraries or modules. Also you device should support OpenGL 4.6 to run compiled application. The repository have some demo instances, note that the **demo_basement** instance is very GPU-intensive (20 - 30 FPS on my RTX 3060), and if your platform is not very powerful maybe you should set lower render resolution to run this instance.
 
If you just want to run application without building or if you want to see more example instances, check the releases of this repository. In 

## Application description

The application consists of a single .exe file and a **resources** folder, which must be located in the same directory. The resources folder contains three subfolders:

- **openGLMaps** contains remappings for OpenGL constants;
- **commonShaders** contains basic shaders for displaying the specified buffer on screen;
- **instances** contains independent user shader packs; only one *instance* can be running at a time. Each *instance* is a folder containing a collection of shaders, textures and other files.

### Running instances

To run an *instance*, you should run ShaderEngine.exe with the *instance* name given as an argument. The name of an *instance* is the name of its folder in the instances directory. If you do not specify an argument, the application will ask you for it at runtime.

To simplify passing the argument, you can write a simple batch file that runs the application with the argument from the current instance folder:
```batch
cd /d %~dp0
cd ../../../
ShaderEngine.exe example
pause
:: use the last line if you need to hold console opened after application close for debug
```
This script will try to run "example" *instance* if located in **applicationFolder/resources/instances/anyInstanceName/**.

When an *instance* is running, the following controls are available:

- **Esc** - close the application;
- **R** - restart *one-shot shaders*;
- **LShift+R** - reload textures files and restart *one-shot shaders*;
- **Alt+R** - reload and recompile all shaders, reload textures files, and restart *one-shot shaders*;
- **Left Mouse Button** - switch free camera mode on/off (in this mode, the cursor disappears and is locked in the center, and you can rotate the camera by moving the mouse);
- **Right Mouse Button** - rotate the camera by moving the mouse without entering free camera mode; *
- **W/S** - move the free camera forward/backward; *
- **A/D** - move the free camera left/right; *
- **Space/LCtrl** - move the free camera up/down; *
- **Mouse Scroll up/down** - increase/decrease camera movement speed (x1.5 per line); *
- **Mouse moving** - overview in free camera mode (yaw and pitch); *
- **Up/Down** - rotate the camera up/down (pitch); *
- **Left/Right** - rotate the camera left/right (yaw); *
- **Q/E** - camera tilt; *
- **PageUp/PageDown** - decrease/increase camera field of view (x2 per second); *
- **I/K** - move the plane up/down; *
- **J/L** - move the plane left/right; *
- **Comma/Period ("<"/">" symbols)** - slow down/speed up time (x2 per press); *
- **numpad / and numpad \*** - decrease/increase the scale parameter; *
- **numpad - and numpad +** - decrease/increase the shift parameter; *
- **F1** - make a screenshot (this will rerun the entire pipeline in the screenshot render resolution).
- **H** - print list of engine provided uniform parameters

\* Most controls do not affect the application by default, but change shader uniform parameters (see the **Available uniform variables** section).

### Configuration guide

Every *instance* must contain **instanceConfig.json** and **pipelineConfig.json**. It should also contain shader files (currently, only vertex and fragment shaders are supported).

Optionally, you can add other files, such as textures in standard image formats. The application loader has been tested with .png and .jpg formats, but other formats supported by stb_image.h should also work.

The config file "**instanceConfig.json**" defines the basic properties of an *instance*, as in the example below:

```json
{
    "fullscreen": false,
    "borderless": false,
    "width": 1280,
    "height": 720,
    "screenshotWidth": 1920,
    "screenshotHeight": 1080,
    "screenshotSuperRes": 2.0,
    "frameRate": 120.0,
    "infoRate": 0.5,
    "logFPS": true,
    "useRenderFences": true,
    "swapRenderFences": false,
    "glfwSwapInterval": 1
}
```

- `"fullscreen"` is optional (set to **false** by default), enables or disables a fullscreen mode (takes full control of the primary monitor, not recommended).
- `"borderless"` enables or disables a entire-screen mode with borderless window (visually similar to fullscreen, but more convenient for switching between windows).
- `"width"` and `"height"` is optional if application runs on entire screen (set to screen size by default), defines render resolution (in non-entire-screen windowed mode: window size = render resolution).
- `"screenshotWidth"` and `"screenshotHeight"` define the screenshot file resolution.
- `"screenshotSuperRes"` is optional (set to **1.0** by default) defines the screenshot render resolution multiplier (render resolution = file resolution * resolution multiplier)
- `"frameRate"` defines the maximum frame rate limit (FPS).
- `"infoRate"` defines the frequency of periodic console logging.
- `"logFPS"` enables or disables current frame rate logging.
- `"useRenderFences"` is optional (set to **true** by default), enables or disables frame synchronization for inputlag reduction.
- `"swapRenderFences"` is optional (set to **false** by default), enables or disables double fence mode (may slightly increase FPS in some cases but increases inputlag too).
- `"glfwSwapInterval"` is optional (set to **1** by default), 1 - v-sync enabled, 0 - v-sync disabled (check GLFW documentation for other modes).

The order of parameters in the presented block does not matter.

The pipeline config file "**pipelineConfig.json**" describes how the application should manage shaders and texture buffers. The basic file structure is presented below:

```json
{
    "texBuffers":
    [
        {
            "texture buffer 0 definition"
        },
        {
            "texture buffer 1 definition"
        }
    ],

    "finalTexBuffer": "texture buffer to render on screen",

    "oneShotShaders":
    [
        {
            "one-shot shader 0 definition"
        },
        {
            "one-shot shader 1 definition"
        }
    ],

    "cycleShaders":
    [
        {
            "cycle shader 0 definition"
        },
        {
            "cycle shader 1 definition"
        }
    ]
}
```

The order of parameters in the presented block does not matter.

*Texture buffers* store textures in GPU memory. Every *texture buffer* defined in the `"texBuffers"` array has the following structure:

```json
{
    "name": "somePrettyTexture",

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

- `"name"` defines the name of the *texture buffer* used to reference this texture in the config file or shader code.
- `"texturePath"` is optional (`"width"` and `"height"` or `"screenScale"` are required if it is not specified). It defines the relative file path in the instance folder from which to load the texture into the buffer. It also sets the buffer size to the image file resolution.
- `"screenScale"` is optional (`"width"` and `"height"` or `"texturePath"` are required if it is not specified). It defines the proportion of the buffer size relative to the current rendering resolution (for example, if defined `"screenScale": 1.0`, the buffer size will be equal to the current render resolution).
- `"width"` and `"height"` are optional (`"screenScale"` or `"texturePath"` are required if they are not specified). They define the constant size of the buffer.
- `"magFilter"` is optional (**GL_LINEAR** by default) and defines an OpenGL texture upscale filtering mode (see **texFilter.txt** in the **openGLMaps** folder for valid constant names).
- `"minFilter"` is optional (**GL_LINEAR** by default) and defines an OpenGL texture downscale filtering mode (see **texFilter.txt** in the **openGLMaps** folder for valid constant names).
- `"texWrapS"` is optional (**GL_CLAMP_TO_BORDER** by default) and defines the OpenGL texture horizontal wrapping mode (see **texWrap.txt** in the **openGLMaps** folder for valid constant names).
- `"texWrapT"` is optional (**GL_CLAMP_TO_BORDER** by default) and defines the OpenGL texture vertical wrapping mode (see **texWrap.txt** in the **openGLMaps** folder for valid constant names).
- `"internalFormat"` is optional (**GL_RGBA** by default) and defines the OpenGL texture internal format (see **texInternalFormat.txt** in the **openGLMaps** folder for valid constant names).
- `"fileFormat"` is optional (set to the `"internalFormat"` value or to a loadable file format if **"texturePath"** is specified by default) and defines the OpenGL loadable texture file format (see **texFormat.txt** in the **openGLMaps** folder for valid constant names).
- `"type"` is optional (**GL_UNSIGNED_BYTE** by default) and defines the OpenGL texture data type used in the loadable file (see **texType.txt** in the **openGLMaps** folder for valid constant names).

All constants in the configuration represent OpenGL constants without the **"GL_"** prefix (for example, `"magFilter": "LINEAR"` defines the OpenGL mag filter as **GL_LINEAR**). The order of parameters in the presented block does not matter.

`"finalTexBuffer"` defines the name of the texture buffer that should be displayed on screen.

*One-shot shaders* execute once at application startup, before *cycle shaders*. These shaders are convenient for texture generation, for example. Here is an abstract example of a *one-shot shader* that does some stuff with two images and generates another texture:

```json
{
    "vertPath": "commonVertexPart.vert",
    "fragPath": "oneShotShaders\\textureMaker.frag",
    "texBuffersIn": ["image1", "image2"],
    "texBufferOut": "somePrettyTexture",
    "uniformParameters": ["@width", "@height"]
}
```

- `"vertPath"` defines a path to the vertex shader.
- `"fragPath"` defines a path to the fragment shader.
- `"texBuffersIn"` defines a list of *texture buffers* that should be accessible from the shader.
- `"texBufferOut"` defines the *texture buffer* to which the shader will render.
- `"uniformParameters"` defines a list of *uniform variables* that should be transmitted to the shader (more about it in the **Available uniform variables** section).

You can attach up to 8 input *texture buffers* to each shader, and you should attach one and only one output *texture buffer*. The shader can use the input textures as defined in your shader program and will render the image to the output texture. You can attach up to 16 uniform variables (see full list in the **Available uniform variables** section).

The definition and properties of *cycle shaders* are similar to those of *one-shot shaders*.

Application running sequence:

1. The shader files are loaded.
2. The shader programs are compiled.
3. The texture files are loaded (if any `"texturePath"` in *texture buffer* is specified).
4. The *one-shot shaders* are run in sequence, as ordered in the `"oneShotShaders"` array.
5. The *cycle shaders* are run in sequence, as ordered in the `"cycleShaders"` array.
6. Step 5 is repeated every frame.

### Available uniform variables and glsl helpers

- `"@width"` - current render buffer width in pixels (window or screenshot resolution);
- `"@height"` - current render buffer height in pixels (window or screenshot resolution);
- `"@time"` - current time from application startup in seconds (**Comma** (**<**) - slow down x2, **Period** (**>**) - speed up x2);
- `"@planeOffset#2"` - 2D vector that is offset by the **I/K/J/L** keys;
- `"@scale"` - additional parameter that changes logarithmically from 0 to +infinity using **numpad /** and **numpad \*** (default value - 1);
- `"@shift"` - additional parameter that changes arithmetically from -infinity to +infinity using **numpad -** and **numpad +** (default value - 0);
- `"@scroll"` - mouse wheel scroll position (1 per line);
- `"@cursorPosition#2"` - mouse cursor position in window space (from 0 to 1);
- `"@cameraSpeed"` - current camera speed (**Scroll up/down** - logarithmic change);
- `"@cameraFov"` - camera field of view (**PageUp/PageDown** - logarithmic change);
- `"@cameraPosition#3"` - 3D camera position (**W/S/A/D/Space/LCtrl**);
- `"@cameraForward#3"` - camera view direction vector;
- `"@cameraRight#3"` - camera orthogonal vector that points to the right side of the view direction;
- `"@cameraUp#3"` - camera orthogonal vector that points to the top side of the view direction;

The "`@`" letter is source specifier (now only engine variables available), and "`#<number>`" is dimensions specifier. To use uniform variable in shader you should enable it in **pipelineConfig.json** and define it in shader with the same name (without "`@`" and "`#<number>`" specifiers) as uniform with corresponding float data type. For example to access `"@time"` and `"@cameraPosition#3"` in shader you should write:
```glsl
layout(location = /*any vacant number*/) uniform float time;
layout(location = /*any vacant number*/) uniform vec3 cameraPosition;
```
Explicit location definition for uniforms was not necessary in OpenGL4.6 (as I tested on my system), but shader validator which i used for syntax highlighting reports implicit uniform location definition as error.

The engine provides custom method to include files in another file. To make this you should write:
```glsl
//@include "relative\path\to\file"
```
Yes, comment specifier `//` is a part of keyword `//@include`. It is designed this way so that shader validator do not annoy user due to the highlight unknown keyword. Also `//@include` chosen instead of `//#include` to separate visually from commented existing glsl provided directives.
