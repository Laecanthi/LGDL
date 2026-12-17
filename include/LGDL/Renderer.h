#pragma once

#include <flat_map>

#include <LGDL/Mesh.h>
#include <LGDL/Types.h>
#include <LGDL/Graphics.h>
#include <LGDL/Camera.h>
#include <LGDL/Glyphs.h>

// renderer specific types
#include <LGDL/RendererTypes.h>

namespace LGDL
{
    class Renderer /******************************* RENDERER CLASS *******************************************/
    {
    public:

        //RAII commented out since Renderer will just die with the context
        //Renderer(const Renderer&) = delete;
        //Renderer& operator=(const Renderer&) = delete;
        //~Renderer();

        // CORE (RendererCore.cpp)
        // used by user

        // main funcs
        void Initialize(const Screen& screen);
        void BeginFrame(const Camera& cam, const Screen& screen);
        void Flush();

        // other funcs
        void SetState(ID target, ID layer);
        
        
        void UpdateFrameBuffer(ID bufferID, Screen& screen);
        void SetUniformValue(ID programID, Uniform uniform, UniformValue value);

        // Add and Create
            // "Create" also adds, it just means that GL resources are being created

        void AddRenderTarget(ID targetID, ID programID, ID bufferID = ID{0}, ID PPpassID = ID{-1});
        void AddTextureToInstanceBatch(ID targetID, ID textureID);

        void CreateShaderProgram(ID programID, const char* vertexPath, const char* fragmentPath, std::vector<Uniform> uniforms, std::vector<UniformValue> values = {});
        void CreateTexture(ID textureID, const std::string& relativePath);
        void CreateFrameBuffer(ID bufferID, ID textureID, const Screen& screen);

        // Getters

        Texture& GetTexture(ID textureID);
        Font& GetFont(ID fontID);

        // DRAW (RendererDraw.cpp)
        // all draw calls

        // generic

        void DrawMesh(const VertexMesh& mesh);
        void PushTriangle(Vec2 v1, Vec2 v2, Vec2 v3);

        // shapes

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

        // text

        void Write(const std::string& text, Vec2 pos, float size, const Font& font, Color color);
        void Write(std::string text, Vec2 pos, float size, const Font& font, Color color, int anchor, float wrapWidth = -1.0f);

        // instances

        void AddInstance(const Transform& transform, Color color);

        // note: these should be made private soon

    private:

        // INTERNAL (RendererInternal.cpp)
        // not used by user

        void InstancedAttributeSetup(const InstanceBatch& batch);
        void AttributeSetup(GeometryBatch& batch);
        void UploadUniforms(ShaderProgram& shader, const Camera& cam, const Screen& screen);
        void DrawInstanceBatch(const InstanceBatch& batch, const ShaderProgram& shader);
        void DrawGeometryBatch(const GeometryBatch& batch);
        void ApplyPostProcessingPass(const PostProcessingPass& pass);
        void SortCommands();

        // class variables

            /*
                * 0: World
                * 5: World Text
                * 10: UI
                * 15: UI Text
            */
        std::flat_map<ID, RenderTarget> renderTargets;
            
            /*
                * -1: none
                * 0: Primitive World
                * 1: Primitive UI
                * 2: Primitive Instance World
                * 3: Primitive Instance UI
                * 4: Default Post Processing
            */
        std::flat_map<ID, ShaderProgram> shaderPrograms; // must have positive IDs
        
            /*
                * 0: default
                * 1: Default Ping
                * 2: Default Pong
                * 3:
            */
        std::flat_map<ID, FrameBuffer> frameBuffers;
            
            /*
                * 0: Roboto (default font 0)
                * 1: Latin Modern Math (default font 1)
                * 2: Default Ping
                * 3: Default Pong
            */
        std::flat_map<ID, Texture> textures;

            /*
                * 0: Roboto (default font 0)
                * 1: Latin Modern Math (default Font 1)
                * 
            */
        std::flat_map<ID, Font> fonts;
        
            /*
                * -1: none
                * 0: Default Blur
                * 
            */
        std::flat_map<ID, PostProcessingPass> PPpasses; // must have positive IDs
            

        DrawState drawState;
        GeometryCache geometryCache;
        GLuint instanceVBO;
        Mesh PPpassMesh;
    };
}