#include <LGDL/Renderer.h>

#include <iostream>
#include <variant>

#include <LGDL/Primitive.h>
#include <LGDL/Shader.h>
#include <LGDL/Math.h>
#include <LGDL/Glyphs.h>

namespace LGDL
{
    void Renderer::DrawMesh(const VertexMesh& mesh)
    {
        DrawCommand cmd;

        cmd.mesh = mesh;

        renderTargets[drawState.target]
            .commands
            .push_back(RenderCommand(cmd, drawState.layer));
    }

    /*void Renderer::PushTriangle(const Vec2& v1, const Vec2& v2, const Vec2& v3) // be aware that this does NOT give any information to the frag shader
    {
        geometryBatch.vertices.push_back(Vertex(v1));
        geometryBatch.vertices.push_back(Vertex(v2));
        geometryBatch.vertices.push_back(Vertex(v3));
    }*/

    void Renderer::DrawRect(const Transform& transform, Color color)
    {
        VertexMesh rect = geometryCache.rect;
        
        SetupPrimitive(rect, transform, color);

        DrawMesh(rect);
    }

    void Renderer::DrawRect(Vec2 pos, Vec2 size, Color color) // draws rect from bottom left corner rather than center
    {
        VertexMesh rect = geometryCache.rect;

        Transform transform;

        transform.scale = size;

        Vec2 end = pos + size;

        transform.position = (pos + end) * 0.5;

        transform.rotation = 0;

        SetupPrimitive(rect, transform, color);

        DrawMesh(rect);
    }

    void Renderer::DrawTriangle(const Transform& transform, Color color)
    {
        VertexMesh triangle = geometryCache.triangle;

        /*std::vector<Vec2> uv = CalculateUVs(triangle);

        ApplyFragData(triangle, color, uv);

        ApplyTransform(triangle, transform);*/

        SetupPrimitive(triangle, transform, color);

        DrawMesh(triangle);
    }

    void Renderer::DrawCircle(int res, const Transform& transform, Color color)
    {
        auto it = geometryCache.circles.find(res);

        if(it != geometryCache.circles.end())
        {
            VertexMesh circle = it->second;

            SetupPrimitive(circle, transform, color);

            DrawMesh(circle);
        }else{

            //std::cout << "New circle res was cached: " << res << "! \n";

            VertexMesh circle = PrimitiveCircle(res);

            circle = CalculateAndApplyUVs(circle); // btw this function returns the mesh in scenarios where there's no original mesh to have modified in the first place

            geometryCache.circles[res] = circle; 

            SetupPrimitive(circle, transform, color, false); // for context the default value for CalculateUVs is false

            DrawMesh(circle);
        }
    }

    void Renderer::DrawArc(int res, float startAngle, float endAngle, const Transform& transform, Color color)
    {
        VertexMesh arc = PrimitiveArc(res, startAngle, endAngle);

        SetupPrimitive(arc, transform, color, true);

        DrawMesh(arc);
    }

    void Renderer::DrawLineArc(int res, float thickness, float startAngle, float endAngle, const Transform& transform, Color color)
    {
        VertexMesh arc = PrimitiveLineArc(res, thickness, startAngle, endAngle);

        SetupPrimitive(arc, transform, color, true);

        DrawMesh(arc);
    }


    /*

    void Renderer::DrawRect(const Transform& transform, const Color& color)
    {
        rectBatch.instances.push_back({transform, color});
    }

    void Renderer::DrawTriangle(const Transform& transform, const Color& color)
    {
        triBatch.instances.push_back({transform, color});
    }

    */

    void Renderer::DrawLine(Vec2 start,  Vec2 end, float thickness, Color color)
    {
        Transform transform;

        Vec2 delta = end - start;

        transform.position = start + (delta * 0.5);

        transform.scale.x = delta.Mag();

        transform.scale.y = thickness;

        transform.rotation = delta.Dir();

        DrawRect(transform, color);
    }

    void Renderer::DrawVector(Vec2 position, Vec2 vector, float thickness, Color color)
    {
        Vec2 end = position + vector;

        //std::cout << end.x << "," << end.y << "\n";

        float mag = vector.Mag();
        
        // ratio of line to head
        float ratio = 0.92f;
        // head size
        float head = 3.5f;

        Vec2 lineStop = (position * (1 - ratio)) + (end * ratio);

        //std::cout << lineStop.x << "," << lineStop.y << "\n";

        DrawLine(position, lineStop, thickness, color);

        Transform transform;

        transform.position = end;
        transform.scale = {mag * (1 - ratio), head * thickness};
        transform.rotation = vector.Dir();

        DrawTriangle(transform, color);
    }

    void Renderer::DrawVectorRef(Vec2 position, Vec2 vector, float ref, float thickness, Color color)
    {
        // ratio of vector to reference
        float ratio = 0.4f;

        float size = vector.Mag() * ratio;

        size = min(max(size, 0.1), vector.Mag());

        Transform transform;
        transform.position = position;
        transform.scale = {size, size};
        transform.rotation = 0;

        DrawLineArc(50, thickness / size, ref, vector.Dir(), transform, color);

        float referenceSize = size / 5;

        Vec2 reference = Polar(ref, size) + position;

        DrawLine(reference - Polar(ref, referenceSize + thickness), reference + Polar(ref, referenceSize), thickness, color);
    }

    void Renderer::DrawRefVector(Vec2 position, Vec2 vector, float ref, float thickness, Color color)
    {
        DrawVectorRef(position, vector, ref, thickness, color);

        DrawVector(position, vector, thickness, color);
    }

    void Renderer::Write(const std::string& text, Vec2 pos, float size, const Font& font, Color color)
    {
        Vec2 penPosition = pos;

        int lines = 0;
        float sizeRatio = size / font.defaultFontSize;

        penPosition += {0, font.lineHeight * sizeRatio};
        
        for(char c : text)
        {
            auto character = GetGlyph(font, static_cast<int>(c));
            Glyph glyph;

            if (Glyph* g = std::get_if<Glyph>(&character)) {
                glyph = *g;
            }else{
                switch(std::get<SpecialCharacter>(character))
                {
                    case SpecialCharacter::Missing:
                        glyph = font.glyphs.at('?');
                        break;
                    case SpecialCharacter::NewLine:
                        ++lines;
                        penPosition = pos + Vec2{0, (1 - lines) * font.lineHeight * sizeRatio};
                        break;
                }
            }

            if(glyph.pos != Vec2{-1, -1})
            {
                InstanceData instance;

                instance.transform.position = penPosition;
                instance.transform.position += {
                    glyph.offset.x * sizeRatio,
                    -glyph.offset.y * sizeRatio
                };

                instance.transform.scale = {
                    glyph.size.x * sizeRatio,
                    -glyph.size.y * sizeRatio
                };

                instance.transform.rotation = 0;

                instance.minUV = glyph.uvMin;
                instance.maxUV = glyph.uvMax;

                instance.color = color;

                renderTargets[drawState.target].instanceBatch.instances.push_back(instance);

                penPosition.x += glyph.advance * sizeRatio;
            }

            

            /*std::cout
                << glyph.offset.x << ", "
                << glyph.offset.y << ", "
                << glyph.size.x << ", "
                << glyph.size.y << "\n";*/
        }
        #if LGDL_GL_DEBUG
        // scan instance data for non-finite values before uploading
        if (!renderTargets[drawState.target].instanceBatch.instances.empty()) {
            const float* fptr = reinterpret_cast<const float*>(renderTargets[drawState.target].instanceBatch.instances.data());
            size_t count = (renderTargets[drawState.target].instanceBatch.instances.size() * sizeof(InstanceData)) / sizeof(float);
            for (size_t i = 0; i < count; ++i) {
                if (!std::isfinite(fptr[i])) {
                    std::cerr << "[GL DEBUG] non-finite in InstanceData at float index " << i << "\n";
                    break;
                }
            }
        }
        #endif
    }

    void Renderer::Write(std::string text, Vec2 pos, float size, const Font& font, Color color, int anchor, float wrapWidth)
    {
        int lines = 0;
        float sizeRatio = size / font.defaultFontSize;

        float width = 0;
        float height = 0;
        Vec2 penPosition = {0, font.lineHeight * sizeRatio};

        for(size_t i = 0; i < text.length(); ++i)
        {
            char c = text[i];
            auto character = GetGlyph(font, static_cast<int>(c));
            Glyph glyph;

            if (Glyph* g = std::get_if<Glyph>(&character)) {
                glyph = *g;
            }else{
                switch(std::get<SpecialCharacter>(character))
                {
                    case SpecialCharacter::Missing:
                        glyph = font.glyphs.at('?');
                        break;
                    case SpecialCharacter::NewLine:
                        ++lines;
                        penPosition.x = 0;
                        penPosition.y += font.lineHeight * sizeRatio;
                        break;
                }
            }

            if(glyph.pos != Vec2{-1, -1})
            {
                penPosition.x += glyph.advance * sizeRatio;

                if(wrapWidth != -1 && penPosition.x > wrapWidth)
                [[unlikely]] {
                    text.insert(i, "\n");
                    ++lines;
                    penPosition.x = 0;
                    penPosition.y += font.lineHeight * sizeRatio;
                }else [[likely]] {
                    width = std::max(width, penPosition.x);
                }
            }
        }

        height = penPosition.y;

        if(wrapWidth != -1) width = wrapWidth;

        // anchors:

        /*
            13 23 33
            12 22 32
            11 21 31
        */

        Vec2 offset = {0,height - font.lineHeight * sizeRatio};

        switch(anchor)
        {
            case(11): // bottom left (default)
                //none
                break;
            case(12): // middle left
                offset.y = -height / 2.0f;
                break;
            case(13): // top left
                offset.y = -height;
                break;

            case(21): // bottom middle
                offset.x = -width / 2.0f;
                break;
            case(22): // middle middle
                offset.x = -width / 2.0f;
                offset.y = -height / 2.0f;
                break;
            case(23): // top midde
                offset.x = -width / 2.0f;
                offset.y = -height;
                break;

            case(31): // bottom right
                offset.x = -width;
                break;
            case(32): // middle right
                offset.x = -width;
                offset.y = -height / 2.0f;
                break;
            case(33): // top right
                offset.x = -width;
                offset.y = -height;
                break;

            default: // bottom left
                break;
        }

        //std::cout << offset.x << ", " << offset.y << "\n";

        Write(text, pos + offset, size, font, color);
    }

    void Renderer::AddInstance(const Transform& transform, Color color)
    {
        InstanceData instance;

        instance.transform = transform;
        instance.color = color;
        instance.minUV = {0,0};
        instance.maxUV = {1,1};

        renderTargets[drawState.target].instanceBatch.instances.push_back(instance);
    }

}