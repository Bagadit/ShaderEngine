cmake_minimum_required(VERSION 3.20)
project(ShaderEngine)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
endif()

# Сообщаем, где мы находимся
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Binary directory: ${CMAKE_BINARY_DIR}")

# 1. Настройка компилятора (MinGW)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Отключаем использование системных DLL, заставляем искать статику
set(BUILD_SHARED_LIBS OFF)

# 2. Импорт GLFW (Статическая сборка из исходников)
# Указываем CMake, чтобы он искал GLFW как статическую библиотеку
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(external/glfw)

# 3. Подключение GLAD (Статическая линковка)
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

# 4. Header-Only библиотеки (GLM, STB)
add_library(glm INTERFACE)
target_include_directories(glm INTERFACE external/glm)

add_library(stb_image INTERFACE)
target_include_directories(stb_image INTERFACE external/stb)

add_library(json INTERFACE)
target_include_directories(json INTERFACE external/json/nlohmann)

# 5. Создание исполняемого файла
set(SOURCES
    src/main.cpp

    src/engine/pipeline/ShadersPipelineController.cpp

    src/graphics/shaderLoader.cpp
    src/graphics/meshController.cpp
    src/graphics/textureController.cpp
    src/graphics/freeCamera.cpp

    src/input/eventController.cpp
    src/input/callback.cpp

    src/utils/logger.cpp
    src/utils/screenshoter.cpp
)

set(HEADERS
    src/engine/pipeline/ShadersPipelineController.hpp

    src/graphics/shaderLoader.hpp
    src/graphics/meshController.hpp
    src/graphics/textureController.hpp
    src/graphics/freeCamera.hpp

    src/input/eventController.hpp
    src/input/callback.hpp
    
    src/utils/logger.hpp
    src/utils/screenshoter.hpp
)
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Определяем макрос DEBUG для Debug-сборки
target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<CONFIG:Release>:NDEBUG>
)

# 6. Линковка всего в один бинарник
target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw        # Собранная выше статическая библиотека glfw
    glad        # Статическая библиотека glad
    glm         # Header-only
    stb_image   # Header-only
    json
    ${GLFW_LIBRARIES} # Доп. линковка для Windows
)

# 7. Специфичные флаги для Windows (MinGW)
if (WIN32)
    # Отключаем консольное окно (Pure GUI)
    #set_target_properties(${PROJECT_NAME} PROPERTIES LINK_FLAGS "-mwindows")
    
    # Статическая линковка с рантаймом C++
    set(CMAKE_EXE_LINKER_FLAGS "-static-libgcc -static-libstdc++ -static")
    
    # Линкуем системные библиотеки OpenGL
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32 glu32)
endif()

#-------------------------------

#Автоматическое копирование ресурсов (Debug - всегда, Release - только при пересобирании src файлов)
if(EXISTS "${CMAKE_SOURCE_DIR}/resources/")
    message(STATUS "Resources directory found")
    
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_custom_target(CopyResources ALL
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/resources"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resources"
            COMMENT "Copying resources to build folder"
            VERBATIM
        )
        add_dependencies(${PROJECT_NAME} CopyResources)
    else()
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/resources"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resources"
            COMMENT "Copying resources to build folder"
            VERBATIM
        )
    endif()
endif()

target_compile_options(${PROJECT_NAME} PRIVATE -Wno-stringop-overflow)