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
    void Renderer::Initialize()
    {
        //rectBatch.mesh = UploadMesh(CreateRectangleMesh()); // creates the rectangle mesh
        //triBatch.mesh = UploadMesh(CreateTriangleMesh()); // creates the triangle mesh

        SetState(0,0);

        /*renderOrder.push_back(0); // world
        renderOrder.push_back(5); // world text
        renderOrder.push_back(10); // ui
        renderOrder.push_back(15); // ui text */
        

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


        // setup attributes
        /*for(int target : renderOrder)
        {
            AttributeSetup(renderTargets[target].geometryBatch);

            // for now, the default instanceBatch mesh is a primitive. This can be overwritten later.

            renderTargets[target].instanceBatch.mesh = UploadMesh(CreateRect({0,1},{1,1},{0,0},{1,0}));
            InstancedAttributeSetup(renderTargets[target].instanceBatch);
        }*/

        // sprite setup

        //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        //renderTargets[5].instanceBatch.texture = LoadTexture("fonts/Roboto/Roboto Bitmap.png");
        //renderTargets[15].instanceBatch.texture = LoadTexture("fonts/Roboto/Roboto Bitmap.png");

        //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        //AttributeSetup(worldBatch);
        //AttributeSetup(rectBatch);
        //AttributeSetup(triBatch);

        // create shader program
        shaderPrograms.emplace(0, CreateShaderProgram(
            "shaders/PrimitiveWorld.vert",
            "shaders/Primitive.frag",
            {"uView"}
        ));

        shaderPrograms.emplace(1, CreateShaderProgram(
            "shaders/PrimitiveUI.vert",
            "shaders/Primitive.frag",
            {"uScreen"}
        ));

        shaderPrograms.emplace(2, CreateShaderProgram(
            "shaders/PrimitiveInstanceWorld.vert",
            "shaders/PrimitiveTexture.frag",
            {"uView", "uTexture0"}
        ));

        shaderPrograms.emplace(3, CreateShaderProgram(
            "shaders/PrimitiveInstanceUI.vert",
            "shaders/PrimitiveTexture.frag",
            {"uScreen", "uTexture0"}
        ));


        /*renderTargets[0].program = &shaderPrograms[0];
        renderTargets[10].program = &shaderPrograms[1];
        renderTargets[5].program = &shaderPrograms[2];
        renderTargets[15].program = &shaderPrograms[3];*/

        AddRenderTarget(0, 0);
        AddRenderTarget(10, 1);
        AddRenderTarget(5, 2);
        AddRenderTarget(15, 3);
    }

    void Renderer::AddRenderTarget(int targetID, int programID, FrameBuffer buffer)
    {
        renderOrder.push_back(targetID);
        
        AttributeSetup(renderTargets[targetID].geometryBatch);
        // for now, the default instanceBatch mesh is a primitive. This can be overwritten later.
        renderTargets[targetID].instanceBatch.mesh = UploadMesh(CreateRect({0,1},{1,1},{0,0},{1,0}));
        InstancedAttributeSetup(renderTargets[targetID].instanceBatch);
        renderTargets[targetID].program = &shaderPrograms[programID];
        renderTargets[targetID].frameBuffer = buffer;
    }

    FrameBuffer Renderer::CreateFrameBuffer(const Screen& screen)
    {
        GLuint fbo;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);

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

        return {fbo, {texture, (int)screen.dimensions.x, (int)screen.dimensions.y, 4}};
    }

    void Renderer::UpdateFrameBuffer(FrameBuffer& buffer, Screen& screen)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, buffer.ID); // bind frame buffer

        glBindTexture(GL_TEXTURE_2D, buffer.texture.ID); // bind texture

        // update texture data
        buffer.texture.width = screen.dimensions.x;
        buffer.texture.height = screen.dimensions.y;

        // regenerate texture
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, screen.dimensions.x, screen.dimensions.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, buffer.texture.ID, 0);

        glBindFramebuffer(GL_FRAMEBUFFER, 0); // bind default frame buffer
    }


     void Renderer::UploadUniforms(ShaderProgram& shader, const Camera& cam, const Screen& screen)
     {
        glUseProgram(shader.ID);

        for(Uniform u : shader.uniforms)
        {
            switch(c_hash(u))
            {
                case "uView"_lgdl:
                {
                    Mat3 view = Multiply(
                        Scale({
                            cam.zoom / cam.aspectRatio,
                            cam.zoom
                        }),
                        Translate({
                            -cam.position.x,
                            -cam.position.y
                        })
                    );

                    glUniformMatrix3fv(
                        shader.GetUniformLocation("uView"),
                        1,
                        GL_TRUE,
                        &view.m[0][0]
                    );

                    break;
                }

                case "uScreen"_lgdl:
                {
                    glUniform2f(
                        shader.GetUniformLocation("uScreen"),
                        screen.dimensions.x,
                        screen.dimensions.y
                    );

                    break;
                }

                case "uTexture0"_lgdl:
                {
                    glUniform1i(
                        shader.GetUniformLocation("uTexture0"),
                        0
                    );

                    break;
                }

                default: // checks for external value
                {
                    GLint loc = shader.GetUniformLocation(u);

                    std::visit([loc](const auto& arg) {
                        using T = std::decay_t<decltype(arg)>;
                        if constexpr (std::is_same_v<T, int>)        glUniform1i(loc, arg);
                        else if constexpr (std::is_same_v<T, float>) glUniform1f(loc, arg);
                        else if constexpr (std::is_same_v<T, Vec2>) glUniform2f(loc, arg.x, arg.y);
                        else if constexpr (std::is_same_v<T, Color>) glUniform4f(loc, arg.r, arg.g, arg.b, arg.a);
                        else if constexpr (std::is_same_v<T, Mat3>) glUniformMatrix3fv(loc, 1, GL_TRUE, &arg.m[0][0]);
                    }, shader.uniformValues.at(u));

                    break;
                }
            }
        }
    }

    void Renderer::SetUniformValue(int programID, Uniform uniform, UniformValue value)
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

        for(int target : renderOrder)
        {
            RenderTarget& t = renderTargets[target];

            if(t.program == nullptr)
            {
                std::cout << "Render target "
                        << target
                        << " has no shader program!\n";
                continue;
            }

            if(t.frameBuffer.ID != 0)
            {
                glBindFramebuffer(GL_FRAMEBUFFER, t.frameBuffer.ID);

                glClearColor(
                    0,0,0,0
                );

                glClear(GL_COLOR_BUFFER_BIT);
            }
        }

        for(auto pair : shaderPrograms) // upload the uniforms for all shaders
        {
            UploadUniforms(pair.second, cam, screen);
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

        for(int target : renderOrder)
        {
            RenderTarget& t = renderTargets[target];

            glUseProgram(t.program->ID); // set shader per target

            glBindFramebuffer(GL_FRAMEBUFFER, t.frameBuffer.ID);

            if(t.frameBuffer.ID == 0)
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
                DrawInstanceBatch(t.instanceBatch, *t.program);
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

    void Renderer::InstancedAttributeSetup(const InstanceBatch& batch)
    {
        // bind batch VAO
        glBindVertexArray(batch.mesh.VAO);

        // bind VBO
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

        // position
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(
            3,
            2,
            GL_FLOAT,
            GL_FALSE,
            sizeof(InstanceData),
            (void*)offsetof(InstanceData, transform.position)
        );
        glVertexAttribDivisor(3, 1);

        // scale
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(
            4,
            2,
            GL_FLOAT,
            GL_FALSE,
            sizeof(InstanceData),
            (void*)offsetof(InstanceData, transform.scale)
        );
        glVertexAttribDivisor(4, 1);

        // rotation
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(
            5,
            1,
            GL_FLOAT,
            GL_FALSE,
            sizeof(InstanceData),
            (void*)offsetof(InstanceData, transform.rotation)
        );
        glVertexAttribDivisor(5, 1);
        
        // color
        glEnableVertexAttribArray(6);
        glVertexAttribPointer(
            6,
            4,
            GL_FLOAT,
            GL_FALSE,
            sizeof(InstanceData),
            (void*)offsetof(InstanceData, color)
        );
        glVertexAttribDivisor(6, 1);

        // minUV
        glEnableVertexAttribArray(7);
        glVertexAttribPointer(
            7,
            2,
            GL_FLOAT,
            GL_FALSE,
            sizeof(InstanceData),
            (void*)offsetof(InstanceData, minUV)
        );
        glVertexAttribDivisor(7, 1);

        // maxUV
        glEnableVertexAttribArray(8);
        glVertexAttribPointer(
            8,
            2,
            GL_FLOAT,
            GL_FALSE,
            sizeof(InstanceData),
            (void*)offsetof(InstanceData, maxUV)
        );
        glVertexAttribDivisor(8, 1);
    }

    void Renderer::AttributeSetup(GeometryBatch& batch)
    {
        int MAX_VERTICES = 50000; // arbitrarily 50k

        glGenVertexArrays(1, &batch.VAO);
        glGenBuffers(1, &batch.VBO);

        glBindVertexArray(batch.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, batch.VBO);

        // allocate empty dynamic buffer
        glBufferData(
            GL_ARRAY_BUFFER,
            sizeof(Vertex) * MAX_VERTICES,
            nullptr,
            GL_DYNAMIC_DRAW
        );

        // pos
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(
            0,
            2,
            GL_FLOAT,
            GL_FALSE,
            sizeof(Vertex),
            (void*)offsetof(Vertex, pos)
        );

        // col
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(
            1,
            4,
            GL_FLOAT,
            GL_FALSE,
            sizeof(Vertex),
            (void*)offsetof(Vertex, col)
        );

        // uv
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(
            2,
            2,
            GL_FLOAT,
            GL_FALSE,
            sizeof(Vertex),
            (void*)offsetof(Vertex, uv)
        );
    }

    void Renderer::DrawInstanceBatch(const InstanceBatch& batch, const ShaderProgram& shader)
    {
        //glUseProgram(SPprimitiveSprite); // this is also now going to assume the shader program is already set
            //despite this being potentially dangerous, it means less passing variables lol
            //hooray for a stateful system, I guess?
            //I mean I know for a fact this is only called in a singular place (as if 5/30/26)

        glBindVertexArray(batch.mesh.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

        /*if(shader.HasUniform(Uniform::Texture0))
        {
            glUniform1i(
                shader.GetUniformLocation(Uniform::Texture0),
                0
            );
        }*/
        glActiveTexture(GL_TEXTURE0);

        glBindTexture(
            GL_TEXTURE_2D,
            batch.texture.ID
        );
        

        
#if LGDL_GL_DEBUG
        if (!batch.instances.empty()) {
            const float* fptr = reinterpret_cast<const float*>(batch.instances.data());
            size_t count = (batch.instances.size() * sizeof(InstanceData)) / sizeof(float);
            for (size_t i = 0; i < count; ++i) {
                if (!std::isfinite(fptr[i])) {
                    std::cerr << "[GL DEBUG] non-finite in InstanceData at float index " << i << "\n";
                    break;
                }
            }
        }
#endif

        glBufferSubData(
            GL_ARRAY_BUFFER,
            0,
            batch.instances.size() * sizeof(InstanceData),
            batch.instances.data()
        );

        glDrawArraysInstanced(
            GL_TRIANGLES,
            0,
            batch.mesh.vertexCount,
            static_cast<GLsizei>(batch.instances.size())
        );
    }

    void Renderer::DrawGeometryBatch(const GeometryBatch& batch) // IMPORTANT: THIS ASSUMES SHADER PROGRAM IS ALREADY SET
    {
        glBindVertexArray(batch.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, batch.VBO);

        
#if LGDL_GL_DEBUG
        if (!batch.vertices.empty()) {
            const float* fptr = reinterpret_cast<const float*>(batch.vertices.data());
            size_t count = (batch.vertices.size() * sizeof(Vertex)) / sizeof(float);
            for (size_t i = 0; i < count; ++i) {
                if (!std::isfinite(fptr[i])) {
                    std::cerr << "[GL DEBUG] non-finite in Vertex at float index " << i << "\n";
                    break;
                }
            }
        }
#endif

        glBufferData(
            GL_ARRAY_BUFFER,
            batch.vertices.size() * sizeof(Vertex),
            batch.vertices.data(),
            GL_DYNAMIC_DRAW
        );

        glDrawArrays(GL_TRIANGLES, 0, batch.vertices.size());

        //std::cout << batch.vertices.size() << "\n";
    }

    void Renderer::SetState(int target, int layer)
    {
        drawState.target = target;
        drawState.layer = layer;
    }

    void Renderer::SortCommands()
    {
        for(auto& pair : renderTargets)
        {
            RenderTarget& target = pair.second;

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

    void Renderer::SortRenderTargets()
    {
        std::stable_sort(
                renderOrder.begin(),
                renderOrder.end(),
                [](int a, int b)
                {
                    return a < b;
                }
        );
    }
}