#pragma once

#include <string>

#include <LGDL/Types.h>

namespace LGDL
{
    struct Texture
    {
        TextureID textureID;

        int width;
        int height;

        int channels;
    };

    Texture LoadTexture(const std::string& relativePath);
}