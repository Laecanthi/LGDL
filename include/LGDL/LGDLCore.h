#pragma once

#include <LGDL/Renderer.h>
#include <string>

typedef struct GLFWwindow GLFWwindow;

namespace LGDL
{
    void SetResourcePath(const std::string& path);
    std::string GetResourcePath();

    std::string ResolvePath(const std::string& relativePath);

    void SetViewport(int width, int height);

    struct InitData
    {
        bool success = false;
        GLFWwindow* window = nullptr;
        Renderer renderer;
        Camera camera;
        Screen screen;
    };

    struct WindowConfig {
        int width = 1280;
        int height = 720;
        const char* title = "LGDL";
        bool vsync = true;
    };

    InitData Initialize(WindowConfig config);
}