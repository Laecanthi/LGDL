#pragma once

#include <vector>
#include <unordered_map>
#include <variant>

#include <LGDL/Types.h>
#include <LGDL/Graphics.h>

// STRUCTS: The structs that go here in Renderer.h either are GLAD specific or Renderer specific
// Anything that may be needed to be used for non renderer purposes (say, in Mesh.h) does not belong here

namespace LGDL
{

    struct DrawState
    {
        ID target;
        ID layer;
    };

    // Uniforms are just strings, ex. "uView"
    using Uniform = const char*;

    // Allowed types
    using UniformValue = std::variant<
        int,
        float,
        Vec2,
        Color, // equivelant to vec4
        Mat3
    >;

    struct ShaderProgram
    {
        ShaderProgramID ID;

        std::unordered_map<std::string_view, UniformID> uniformLocations;

        std::vector<Uniform> uniforms; // this can just be a list, order doesn't actually matter since this is just for initialization

        std::unordered_map<std::string_view, UniformValue> uniformValues; // for external uniforms

        // reserved uniforms:
        /*
            * uView: Matrix3fv, matrix to get from world space to screen space
            * uScreen: 2f, size of screen
            * uTexture0: 1i, for the instance batch texture
        */

        [[nodiscard]] UniformID GetUniformLocation(std::string_view u) const
        {
            return uniformLocations.at(u); // if a uniform cannot be found, that is a bug
        }

        [[nodiscard]] bool HasUniform(std::string_view u) const
        {
            return uniformLocations.contains(u);
        }
    };

    struct FrameBuffer
    {
        FrameBufferID bufferID;

        ID textureID;
    };

    struct PostProcessingPass
    {
        ID programID;

        int iterations; // one ping and one pong is a single iteration

        ID pingBufferID;
        ID pongBufferID;

        std::vector<Uniform> uniforms;
        std::vector<UniformValue> pingUniformValues;
        std::vector<UniformValue> pongUniformValues;

        //ID inputTextureID; // no input texture ID, ping will always start by reading from the pong texture
        //ID outputTextureID; // for now, no output texture ID, 
            //it will always bind the default buffer at the end, drawing that way
    };

    struct RenderTarget
    {
        std::vector<RenderCommand> commands; // RenderCommand is an std::varient
            // can be either a DrawCommand (goes into geometryBatch)
                // draw commands must be flattened before going into the batch
            // or InstanceData (goes into instanceBatch)
                // instance data can go directly into the batch

        // note: I could probably make the batches also a varient, because of how shaders get assigned there can't be both anyways
            // for now, they will stay seperate. However; things will break if attempting to use both batch types in the same target
            // because of that, it probably wouldn't be a bad idea to clarify what type of batch each RenderTarget uses

        GeometryBatch geometryBatch;
            // requires a VBO, VAO, and a list of Vertex (vertices)

        InstanceBatch instanceBatch;
            // requires a Mesh (mesh), Texture (texture), and list of InstanceData (instances)

        ID programID = ID{-1}; // ID of shader in shaderPrograms, not to be confused with the ShaderProgramID
            // render target should never edit program, only read from it

        ID bufferID = ID{0};

        ID PPpassID = ID{-1}; // -1 means none
    };
}