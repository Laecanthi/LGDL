#version 330 core

in vec4 vColor;
in vec2 vUV;

uniform sampler2D uTexture0;

out vec4 FragColor;

const float pixelSize = 1.0 / 300.0;

void main()
{
    vec4 center = texture(uTexture0, vUV);

    // Blur the alpha only on the outside. Center samples inside the mask stay unchanged.
    float outsideAlpha = 0.0;
    float totalWeight = 0.0;

    const float radii[3] = float[3](1.0, 2.0, 3.0);
    const float weights[3] = float[3](4.0, 2.0, 1.0);

    for (int r = 0; r < 3; r++)
    {
        float distance = pixelSize * radii[r];

        outsideAlpha += texture(uTexture0, vUV + vec2(-distance, 0.0)).w * weights[r];
        outsideAlpha += texture(uTexture0, vUV + vec2( distance, 0.0)).w * weights[r];
        outsideAlpha += texture(uTexture0, vUV + vec2(0.0, -distance)).w * weights[r];
        outsideAlpha += texture(uTexture0, vUV + vec2(0.0,  distance)).w * weights[r];

        outsideAlpha += texture(uTexture0, vUV + vec2(-distance, -distance)).w * weights[r] * 0.5;
        outsideAlpha += texture(uTexture0, vUV + vec2( distance, -distance)).w * weights[r] * 0.5;
        outsideAlpha += texture(uTexture0, vUV + vec2(-distance,  distance)).w * weights[r] * 0.5;
        outsideAlpha += texture(uTexture0, vUV + vec2( distance,  distance)).w * weights[r] * 0.5;

        totalWeight += weights[r] * 6.0;
    }

    outsideAlpha /= totalWeight;

    if (center.w > 0.05)
    {
        FragColor = center;
    }
    else
    {
        FragColor = vec4(vColor.xyz, outsideAlpha);
    }
}