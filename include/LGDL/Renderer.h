#pragma once

#include <vector>
#include <unordered_map>
#include <variant>
#include <flat_map>
//#include <deque>

#include <LGDL/Mesh.h>
#include <LGDL/Types.h>
#include <LGDL/Graphics.h>
#include <LGDL/Camera.h>
#include <LGDL/Glyphs.h>

namespace LGDL
{

    // STRUCTS: The structs that go here in Renderer.h either are GLAD specific or Renderer specific
        // Anything that may be needed to be used for non renderer purposes (say, in Mesh.h) do not belong here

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
        FrameBufferID ID;

        Texture texture;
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

        FrameBuffer frameBuffer;
    };


    class Renderer /******************************* RENDERER CLASS *******************************************/
    {
    public:

        // CORE (RendererCore.cpp)
        // used by user

        // main funcs
        void Initialize();
        void BeginFrame(const Camera& cam, const Screen& screen);
        void Flush();

        // other funcs
        void SetState(ID target, ID layer);
        void SortCommands();
        //void SortRenderTargets();
        void AddRenderTarget(ID targetID, ID programID, FrameBuffer buffer = {FrameBufferID{0}, {0, 0, 0, 0}});
        [[nodiscard]] FrameBuffer CreateFrameBuffer(const Screen& screen); // note: FrameBuffers will be part of the renderer soon
        void UpdateFrameBuffer(FrameBuffer& buffer, Screen& screen);
        void SetUniformValue(ID programID, Uniform uniform, UniformValue value);

        // DRAW (RendererDraw.cpp)
        // all draw calls

        void DrawMesh(const VertexMesh& mesh);
        void PushTriangle(Vec2 v1, Vec2 v2, Vec2 v3);

        void DrawRect(const Transform& transform, Color color);
        void DrawRect(Vec2 pos, Vec2 size, Color color);

        void DrawTriangle(const Transform& transform, Color color);

        void DrawCircle(int res, const Transform& transform, Color color);

        void DrawArc(int res, float startAngle, float endAngle, const Transform& transform, Color color);
        void DrawLineArc(int res, float thickness, float startAngle, float endAngle, const Transform& transform, Color color);

        void DrawLine(Vec2 start, Vec2 end, float thickness, Color color);

        void DrawVector(Vec2 position, Vec2 vector, float thickness, Color color);
        void DrawVectorRef(Vec2 position, Vec2 vector, float ref, float thickness, Color color);
        void DrawRefVector(Vec2 position, Vec2 vector, float ref, float thickness, Color color);

            // (text)

        void Write(const std::string& text, Vec2 pos, float size, const Font& font, Color color);
        void Write(const std::string& text, Vec2 pos, float size, const Font& font, Color color, int anchor);

        void AddInstance(const Transform& transform, Color color);


        //void DrawVector(const Vec2& position, const float angle, const float mag, const float& thickness, const Color& color);


        // note: these should be made private soon

        std::flat_map<ID, RenderTarget> renderTargets;
        std::flat_map<ID, ShaderProgram> shaderPrograms; // must have positive IDs

    private:

        // INTERNAL (RendererInternal.cpp)
        // not used by user

        void InstancedAttributeSetup(const InstanceBatch& batch);
        void AttributeSetup(GeometryBatch& batch);
        void UploadUniforms(ShaderProgram& shader, const Camera& cam, const Screen& screen);
        void DrawInstanceBatch(const InstanceBatch& batch, const ShaderProgram& shader);
        void DrawGeometryBatch(const GeometryBatch& batch);

        DrawState drawState;

        GeometryCache geometryCache;
        
        GLuint instanceVBO;

        //std::vector<int> renderOrder; // the order that the render targets are drawn, often is sorted
    };
}