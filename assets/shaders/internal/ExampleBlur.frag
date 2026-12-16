#version 330 core

in vec2 vUV;

uniform sampler2D uTexture0;
uniform vec2 uScreen;
uniform vec2 uDir;

out vec4 FragColor;

void main()
{
    const float gaussian[5] = float[5](1.0, 4.0, 6.0, 4.0, 1.0);
    vec2 texelSize = vec2(1.0 / uScreen.x, 1.0 / uScreen.y);

    vec3 premultipliedRGB = vec3(0.0);
    float blurredAlpha = 0.0;
    float totalWeight = 0.0;

    for (int i = -2; i <= 2; i++)
    {
        float kernelWeight = gaussian[i + 2];
        vec4 tex = texture(
            uTexture0,
            vUV + uDir * vec2(float(i), float(i)) * texelSize
        );

        premultipliedRGB += tex.rgb * tex.a * kernelWeight;
        blurredAlpha += tex.a * kernelWeight;
        totalWeight += kernelWeight;
    }

    blurredAlpha /= totalWeight;
    premultipliedRGB /= totalWeight;

    vec3 finalRGB = vec3(0.0);
    if (blurredAlpha > 0.0001)
        finalRGB = premultipliedRGB / blurredAlpha;

    FragColor = vec4(finalRGB, blurredAlpha);

    //FragColor = vec4(vUV, 0, 1);
}