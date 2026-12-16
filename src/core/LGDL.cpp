#include <LGDL/LGDLCore.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <fstream>

namespace LGDL
{
    static std::string g_ResourcePath = "";

    void SetResourcePath(const std::string& path)
    {
        g_ResourcePath = path;
    }

    std::string GetResourcePath()
    {
        return g_ResourcePath;
    }

    std::string ResolvePath(const std::string& relativePath)
    {
        return g_ResourcePath + "/" + relativePath;
    }

    void SetViewport(int width, int height)
    {
        glViewport(0, 0, width, height);
    }

    InitData Initialize(WindowConfig config)
    {
        float widthf = static_cast<float>(config.width);
        float heightf = static_cast<float>(config.height);
        InitData d = {false, nullptr, Renderer{}, Camera{{0.0f, 0.0f}, 1.0f, widthf/heightf}, Screen{widthf, heightf}};

        if (!glfwInit())
        {
            std::cerr << "Failed to initialize GLFW." << std::endl;
            return d;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        glfwWindowHint(GLFW_SAMPLES, 4);

        GLFWwindow* window = glfwCreateWindow(config.width, config.height, config.title, nullptr, nullptr);
        if (!window)
        {
            std::cerr << "Failed to create GLFW window." << std::endl;
            glfwTerminate();
            return d;
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(config.vsync ? 1 : 0);

        if (!gladLoadGLLoader((GLADloadproc)(void*)glfwGetProcAddress))
        {
            std::cerr << "Failed to initialize LGDL." << std::endl;
            glfwDestroyWindow(window);
            glfwTerminate();
            return d;
        }

        LGDL::SetResourcePath("assets");
        LGDL::SetViewport(config.width, config.height);

        d.renderer.Initialize(d.screen);
        d.window = window;
        d.success = true;

        return d;
    }
}