#version 330 core

layout (location = 0) in vec2 aPos;
// no color
layout (location = 2) in vec2 aUV;


// out

out vec2 vUV;

void main()
{
    gl_Position = vec4(aPos * vec2(2) - vec2(1), 0.0, 1.0);

    vUV = aUV;
}