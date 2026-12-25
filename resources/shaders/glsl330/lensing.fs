#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

#define MAX_LENSES 8

uniform sampler2D texture0;
uniform sampler2D depthTexture;

uniform vec2 lensScreenPos[MAX_LENSES];
uniform float lensRadius[MAX_LENSES];
uniform float lensViewDepth[MAX_LENSES];
uniform int isBehindCamera[MAX_LENSES];

uniform int lensCount;
uniform float lensingStrength;
uniform float aspectRatio;

uniform float nearPlane;
uniform float farPlane;

out vec4 finalColor;

float LinearizeDepth(float depth)
{
    float z = depth * 2.0 - 1.0;

    return (2.0 * nearPlane * farPlane) /
           (farPlane + nearPlane -
           z * (farPlane - nearPlane));
}

void main()
{
    vec2 uv = fragTexCoord;
    vec2 aspect = vec2(aspectRatio, 1.0);

    float sceneDepth = LinearizeDepth(
        texture(depthTexture, uv).r
    );

    vec2 totalOffset = vec2(0.0);

    for (int i = 0; i < min(lensCount, MAX_LENSES); i++)
    {
        if (isBehindCamera[i] != 0)
            continue;

        float lensDepth = lensViewDepth[i];

        // Do not distort objects in front of the black hole.
        float epsilon = max(0.01, lensDepth * 0.0001);

        float rawDepth = texture(depthTexture, uv).r;
        bool isBackground = rawDepth >= 0.99999;

        if (!isBackground && sceneDepth + epsilon < lensDepth)
            continue;

        vec2 delta = (uv - lensScreenPos[i]) * aspect;
        float dist = length(delta);

        if (dist < 0.00001)
            continue;

        float radius = max(lensRadius[i], 0.00001);

        // Preserve the event horizon.
        if (dist <= radius)
            continue;

        vec2 direction = delta / dist;

        // Approximate the Einstein radius.
        float einsteinRadius = radius * 3.0 + 0.002;

        // Gravitational deflection.
        float deflection =
            (einsteinRadius * einsteinRadius) / dist;

        deflection *= lensingStrength;

        // Avoid sampling the black event horizon itself.
        float sourceDist = max(
            dist - deflection,
            radius * 1.05
        );

        vec2 sourceUV =
            lensScreenPos[i] +
            (direction * sourceDist) / aspect;

        vec2 offset = sourceUV - uv;

        totalOffset += offset;
    }

    vec2 distortedUV = clamp(
        uv + totalOffset,
        vec2(0.001),
        vec2(0.999)
    );

    finalColor = texture(texture0, distortedUV) * fragColor;
}
