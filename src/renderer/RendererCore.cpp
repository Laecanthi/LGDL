#include <LGDL/Renderer.h>

#include <iostream>
#include <glad/glad.h>
#include <algorithm>
#include <cmath>
#include <variant>
#include <unordered_map>

#include <LGDL/Primitive.h>
#include <LGDL/Shader.h>
#include <LGDL/Math.h>
#include <LGDL/Texture.h>

#ifndef LGDL_GL_DEBUG
#define LGDL_GL_DEBUG 0
#endif

#if LGDL_GL_DEBUG
static void GLDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam)
{
    (void)source; (void)type; (void)id; (void)severity; (void)length; (void)userParam;
    std::cerr << "[GL DEBUG] " << message << " (id=" << id << ", severity=" << severity << ")\n";
}
#endif

static_assert(std::is_same_v<LGDL::GLuint, ::GLuint>);

namespace LGDL
{
    void Renderer::Initialize(const Screen& screen)
    {

        SetState(ID{0},ID{0});
        

        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        //glEnable(GL_MULTISAMPLE);
        
#if LGDL_GL_DEBUG
    #if defined(GL_DEBUG_OUTPUT)
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(GLDebugCallback, nullptr);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    #else
        std::cerr << "[GL DEBUG] KHR_debug not available\n";
    #endif
#endif

        int MAX_INSTANCES = 5000; // arbitrary max instances being 5k.
        int MAX_VERTICES = 50000; // arbitraryt max vertices being 50k.

        // create VBO
        glGenBuffers(1, &instanceVBO);
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(InstanceData) * MAX_INSTANCES, nullptr, GL_DYNAMIC_DRAW);

        // cache primitives

        geometryCache.rect = CalculateAndApplyUVs(PrimitiveRect());
        geometryCache.triangle = CalculateAndApplyUVs(PrimitiveTriangle());
        geometryCache.circles[3] =  CalculateAndApplyUVs(PrimitiveCircle(3));
        geometryCache.circles[4] =  CalculateAndApplyUVs(PrimitiveCircle(4));
        geometryCache.circles[6] =  CalculateAndApplyUVs(PrimitiveCircle(6));
        geometryCache.circles[12] =  CalculateAndApplyUVs(PrimitiveCircle(12));
        geometryCache.circles[24] =  CalculateAndApplyUVs(PrimitiveCircle(24));
        geometryCache.circles[50] =  CalculateAndApplyUVs(PrimitiveCircle(50));
        geometryCache.circles[100] =  CalculateAndApplyUVs(PrimitiveCircle(100));


        // create shader program
        CreateShaderProgram(ID{0},
            "shaders/internal/PrimitiveWorld.vert",
            "shaders/internal/Primitive.frag",
            {"uView"}
        );

        CreateShaderProgram(ID{1},
            "shaders/internal/PrimitiveUI.vert",
            "shaders/internal/Primitive.frag",
            {"uScreen"}
        );

        CreateShaderProgram(ID{2},
            "shaders/internal/PrimitiveInstanceWorld.vert",
            "shaders/internal/PrimitiveTexture.frag",
            {"uView", "uTexture0"}
        );

        CreateShaderProgram(ID{3},
            "shaders/internal/PrimitiveInstanceUI.vert",
            "shaders/internal/PrimitiveTexture.frag",
            {"uScreen", "uTexture0"}
        );

        CreateShaderProgram(ID{4},
            "shaders/internal/PrimitiveScreen.vert",
            "shaders/internal/ExampleBlur.frag",
            {"uScreen", "uTexture0", "uDir"},
            {0, 0, Vec2(0, 1)}
        );

        frameBuffers[ID{0}] = {FrameBufferID{0}, ID{0}};
        CreateFrameBuffer(ID{1}, ID{2}, screen);
        CreateFrameBuffer(ID{2}, ID{3}, screen);

        AddRenderTarget(ID{0}, ID{0});
        AddRenderTarget(ID{10}, ID{1});
        AddRenderTarget(ID{5}, ID{2});
        AddRenderTarget(ID{15}, ID{3});

        // default PPpass

        PPpasses[ID{0}] = {ID{4},
                           6,
                           ID{1}, ID{2},
                           {"uDir"}, {Vec2(0,1)}, {Vec2(1,0)}};

        PPpassMesh = UploadMesh(CreateRect({0,1},{1,1},{0,0},{1,0}));

        // default fonts

        CreateTexture(ID{0}, "fonts/internal/Roboto/Roboto.png");
        CreateTexture(ID{1}, "fonts/internal/LatinModernMath/LatinModernMath.png");

        fonts[ID{0}] = CreateFont("fonts/internal/Roboto/Roboto.json", textures[ID{0}]);
        fonts[ID{1}] = CreateFont("fonts/internal/LatinModernMath/LatinModernMath.json", textures[ID{1}]);

        AddTextureToInstanceBatch(ID{5}, ID{1});
        AddTextureToInstanceBatch(ID{10}, ID{0});
    }

    void Renderer::AddRenderTarget(ID targetID, ID programID, ID bufferID, ID PPpassID)
    {
        //renderOrder.push_back(targetID);
        
        AttributeSetup(renderTargets[targetID].geometryBatch);
        // for now, the default instanceBatch mesh is a primitive. This can be overwritten later.
        renderTargets[targetID].instanceBatch.mesh = UploadMesh(CreateRect({0,1},{1,1},{0,0},{1,0}));
        InstancedAttributeSetup(renderTargets[targetID].instanceBatch);
        renderTargets[targetID].programID = programID;
        renderTargets[targetID].bufferID = bufferID;
        renderTargets[targetID].PPpassID = PPpassID;
    }

    void Renderer::AddTextureToInstanceBatch(ID targetID, ID textureID)
    {
        renderTargets[targetID].instanceBatch.textureID = textureID;
    }

    void Renderer::CreateShaderProgram(ID programID, const char* vertexPath, const char* fragmentPath, std::vector<Uniform> uniforms, std::vector<UniformValue> values)
    {
        shaderPrograms[programID] = LGDL::CreateShaderProgram( //awkward that it's named the same thing, but it's okay :)
            vertexPath,
            fragmentPath,
            uniforms,
            values
        );
    }

    void Renderer::CreateTexture(ID textureID, const std::string& relativePath)
    {
        textures[textureID] = LoadTexture(relativePath);
    }

    void Renderer::CreateFrameBuffer(ID bufferID, ID textureID, const Screen& screen)
    {
        GLuint fbo;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);

        if(textures.contains(textureID)) return;

        GLuint texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, screen.dimensions.x, screen.dimensions.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

        glBindFramebuffer(GL_FRAMEBUFFER, 0); // bind default frame buffer

        textures[textureID] = {TextureID{texture}, (int)screen.dimensions.x, (int)screen.dimensions.y, 4};

        frameBuffers[bufferID] = {FrameBufferID{fbo}, textureID};
    }

    void Renderer::UpdateFrameBuffer(ID bufferID, Screen& screen)
    {

        glBindFramebuffer(GL_FRAMEBUFFER, frameBuffers[bufferID].bufferID); // bind frame buffer

        glBindTexture(GL_TEXTURE_2D, textures[frameBuffers[bufferID].textureID].textureID); // bind texture

        // update texture data
        textures[frameBuffers[bufferID].textureID].width = screen.dimensions.x;
        textures[frameBuffers[bufferID].textureID].height = screen.dimensions.y;

        // regenerate texture
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, screen.dimensions.x, screen.dimensions.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[frameBuffers[bufferID].textureID].textureID, 0);

        glBindFramebuffer(GL_FRAMEBUFFER, 0); // bind default frame buffer
    }

    Texture& Renderer::GetTexture(ID textureID)
    {
        return textures[textureID];
    }

    Font& Renderer::GetFont(ID fontID)
    {
        return fonts[fontID];
    }

    void Renderer::SetUniformValue(ID programID, Uniform uniform, UniformValue value)
    {
        shaderPrograms[programID].uniformValues[uniform] = value;
    }

    void Renderer::BeginFrame(const Camera& cam, const Screen& screen)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0); // default frame buffer

        glClearColor(
            0.1f,
            0.2f,
            0.3f,
            1.0f
        );

        glClear(GL_COLOR_BUFFER_BIT);

        //for(int target : renderOrder)
        /*
        for(const auto& [id, t] : renderTargets)
        {
            //RenderTarget& t = renderTargets[target];

            if(t.programID == -1)
            {
                std::cout << "Render target "
                        << id
                        << " has no shader program!\n";
                continue;
            }
        }
        */

        for(const auto& [id, b] : frameBuffers) // clear all framebuffers
            {
                if(id == 0) continue;

                glBindFramebuffer(GL_FRAMEBUFFER, b.bufferID);

                glClearColor(
                    0,0,0,0
                );

                glClear(GL_COLOR_BUFFER_BIT);
            }

        for(const auto& [id, p] : shaderPrograms) // upload the uniforms for all shaders
        {
            UploadUniforms(p, cam, screen);
        }
    }

    void Renderer::Flush()
    {
        // set shader program and VBO
        //glUseProgram(shaderProgram);
        //glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

        // draw batches
        //DrawGeometryBatch(worldBatch);
        //DrawInstanceBatch(rectBatch);
        //DrawInstanceBatch(triBatch);

        SortCommands();

        //for(int target : renderOrder)
        for(const auto& [id, t] : renderTargets)
        {
            //RenderTarget& t = renderTargets[target];

            ShaderProgram program = shaderPrograms[t.programID];

            glUseProgram(program.ID); // set shader per target

            glBindFramebuffer(GL_FRAMEBUFFER, frameBuffers[t.bufferID].bufferID);

            if(frameBuffers[t.bufferID].bufferID == 0)
            {
                glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            }else{
                glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            }

            if(t.geometryBatch.vertices.size() != 0)
            {
                DrawGeometryBatch(t.geometryBatch); // draw target's batch
            }
            if(t.instanceBatch.instances.size() != 0)
            {
                DrawInstanceBatch(t.instanceBatch, program);
            }
            

            t.geometryBatch.vertices.clear(); // clear batch data
            t.commands.clear(); // clear commands
            t.instanceBatch.instances.clear(); // clears instances

#if LGDL_GL_DEBUG
            GLenum err;
            while((err = glGetError()) != GL_NO_ERROR) {
                std::cerr << "[GL ERROR] " << err << " after drawing target " << target << "\n";
            }

            GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
            if (status != GL_FRAMEBUFFER_COMPLETE) {
                std::cerr << "[GL FBO STATUS] " << status << " on target " << target << "\n";
            }
#endif

            if(t.PPpassID != -1)
            {
                ApplyPostProcessingPass(PPpasses[t.PPpassID]);
            }


            //std::cout << t.commands.size() << ", " << t.geometryBatch.vertices.size() << "\n";
        }

        //DrawInstanceBatch(textBatch);

        //std::cout << textBatch.instances.size() << "\n";

        //textBatch.instances.clear();

        //std::cout << renderTargets.size() << "\n";

        //clear batches
        //worldBatch.vertices.clear();
        //rectBatch.instances.clear();
        //triBatch.instances.clear();
    }

    void Renderer::SetState(ID target, ID layer)
    {
        drawState.target = target;
        drawState.layer = layer;
    }

    void Renderer::SortCommands()
    {
        for(const auto& [id, target] : renderTargets)
        {
            //RenderTarget& target = pair.second;

            // sort commands by layer
            std::stable_sort(
                target.commands.begin(),
                target.commands.end(),
                [](const RenderCommand& a, const RenderCommand& b)
                {
                    return a.layer < b.layer;
                }
            );

            size_t totalVertices = 0;

            for(const RenderCommand& cmd : target.commands)
            {
                std::visit([&](auto&& data)
                {
                    using T = std::decay_t<decltype(data)>;

                    if constexpr(std::is_same_v<T, DrawCommand>)
                    {
                        totalVertices += data.mesh.vertices.size();
                    }
                }, cmd.command);
            }

            //target.geometryBatch.vertices.clear();
            //target.instanceBatch.instances.clear();

            target.geometryBatch.vertices.reserve(totalVertices);

            for(const RenderCommand& cmd : target.commands)
            {
                std::visit([&](auto&& data)
                {
                    using T = std::decay_t<decltype(data)>;

                    if constexpr(std::is_same_v<T, DrawCommand>)
                    {
                        target.geometryBatch.vertices.insert(
                            target.geometryBatch.vertices.end(),
                            data.mesh.vertices.begin(),
                            data.mesh.vertices.end()
                        );
                    }
                    else if constexpr(std::is_same_v<T, InstanceData>)
                    {
                        target.instanceBatch.instances.push_back(data);
                    }
                }, cmd.command);
            }


        }
    }

    /*void Renderer::SortRenderTargets()
    {
        std::stable_sort(
                renderOrder.begin(),
                renderOrder.end(),
                [](int a, int b)
                {
                    return a < b;
                }
        );
    }*/
}