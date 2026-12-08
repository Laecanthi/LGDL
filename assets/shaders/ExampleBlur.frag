#version 330 core

in vec4 vColor;
in vec2 vUV;

uniform sampler2D uTexture0;
uniform vec2 uScreen;

out vec4 FragColor;

void main()
{
    const float gaussian[5] = float[5](1.0, 4.0, 6.0, 4.0, 1.0);
    vec2 texelSize = vec2(1.0 / uScreen.x, 1.0 / uScreen.y);

    vec3 premultipliedRGB = vec3(0.0);
    float blurredAlpha = 0.0;
    float totalWeight = 0.0;

    for (int y = -2; y <= 2; y++)
    {
        for (int x = -2; x <= 2; x++)
        {
            float kernelWeight = gaussian[x + 2] * gaussian[y + 2];
            vec4 tex = texture(
                uTexture0,
                vUV + vec2(float(x), float(y)) * texelSize
            );

            premultipliedRGB += tex.rgb * tex.a * kernelWeight;
            blurredAlpha += tex.a * kernelWeight;
            totalWeight += kernelWeight;
        }
    }

    blurredAlpha /= totalWeight;
    premultipliedRGB /= totalWeight;

    vec3 finalRGB = vec3(0.0);
    if (blurredAlpha > 0.0001)
        finalRGB = premultipliedRGB / blurredAlpha;

    FragColor = vec4(finalRGB, blurredAlpha);
}