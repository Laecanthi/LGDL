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

namespace LGDL
{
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
            textures[batch.textureID].textureID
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

    void Renderer::ApplyPostProcessingPass(const PostProcessingPass& pass)
    {
        FrameBuffer& ping = frameBuffers[pass.pingBufferID];
        FrameBuffer& pong = frameBuffers[pass.pongBufferID];

        std::size_t uniformCount = pass.uniforms.size();

        //Mesh mesh = UploadMesh(CreateRect({0,1},{1,1},{0,0},{1,0}));

        glBindVertexArray(PPpassMesh.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, PPpassMesh.VBO);

        glUseProgram(shaderPrograms[pass.programID].ID);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        //glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

        for(int iter = pass.iterations; iter >= 0; --iter)
        {
            for(std::size_t i = 0; i < uniformCount; ++i)
            {
                GLint loc = glGetUniformLocation(shaderPrograms[pass.programID].ID, pass.uniforms[i]);

                std::visit([loc](const auto& arg) {
                    using T = std::decay_t<decltype(arg)>;
                    if constexpr (std::is_same_v<T, int>)        glUniform1i(loc, arg);
                    else if constexpr (std::is_same_v<T, float>) glUniform1f(loc, arg);
                    else if constexpr (std::is_same_v<T, Vec2>) glUniform2f(loc, arg.x, arg.y);
                    else if constexpr (std::is_same_v<T, Color>) glUniform4f(loc, arg.r, arg.g, arg.b, arg.a);
                    else if constexpr (std::is_same_v<T, Mat3>) glUniformMatrix3fv(loc, 1, GL_TRUE, &arg.m[0][0]);
                }, pass.pingUniformValues[i]);
            }

            glBindFramebuffer(GL_FRAMEBUFFER, pong.bufferID);
            //glBindFramebuffer(GL_FRAMEBUFFER, 0);

            
            glClearColor(
                0,0,0,0
            );

            glClear(GL_COLOR_BUFFER_BIT);
            

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(
                GL_TEXTURE_2D,
                textures[ping.textureID].textureID
            );

            glDrawArrays(GL_TRIANGLES, 0, PPpassMesh.vertexCount);

            for(std::size_t i = 0; i < uniformCount; ++i)
            {
                GLint loc = glGetUniformLocation(shaderPrograms[pass.programID].ID, pass.uniforms[i]);

                std::visit([loc](const auto& arg) {
                    using T = std::decay_t<decltype(arg)>;
                    if constexpr (std::is_same_v<T, int>)        glUniform1i(loc, arg);
                    else if constexpr (std::is_same_v<T, float>) glUniform1f(loc, arg);
                    else if constexpr (std::is_same_v<T, Vec2>) glUniform2f(loc, arg.x, arg.y);
                    else if constexpr (std::is_same_v<T, Color>) glUniform4f(loc, arg.r, arg.g, arg.b, arg.a);
                    else if constexpr (std::is_same_v<T, Mat3>) glUniformMatrix3fv(loc, 1, GL_TRUE, &arg.m[0][0]);
                }, pass.pongUniformValues[i]);
            }

            if(iter>0)
            {
                glBindFramebuffer(GL_FRAMEBUFFER, ping.bufferID);

                glClearColor(
                    0,0,0,0
                );
                glClear(GL_COLOR_BUFFER_BIT);
                
            }else{
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            }

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(
                GL_TEXTURE_2D,
                textures[pong.textureID].textureID
            );

            glDrawArrays(GL_TRIANGLES, 0, PPpassMesh.vertexCount);
        }
    }
}