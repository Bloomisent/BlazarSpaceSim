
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

        // Ignore pixels belonging to objects in front
        // of this black hole.
        float epsilon = max(0.01, lensDepth * 0.0001);

        if (sceneDepth + epsilon < lensDepth)
            continue;

        vec2 delta = (uv - lensScreenPos[i]) * aspect;

        float distanceToLens = length(delta);

        if (distanceToLens < 0.00001)
            continue;

        float radius = max(lensRadius[i], 0.00001);

        // No distortion inside the event horizon.
        if (distanceToLens <= radius)
            continue;

        // Distance outside the event horizon.
        float outsideDistance = distanceToLens - radius;

        // Smoothly fade the effect over a wider region.
        float influenceRadius = radius * 12.0 + 0.025;

        float t = clamp(
            outsideDistance / influenceRadius,
            0.0,
            1.0
        );

        float falloff = (1.0 - t) * (1.0 - t);

        // Strongest near the horizon, weaker farther away.
        float distortion = lensingStrength
                         * 0.002
                         * falloff;

        // Limit the maximum displacement.
        distortion = min(distortion, 0.025);

        vec2 direction = delta / distanceToLens;

        // Pull the source sample away from the lens,
        // producing the visible magnification/bending.
        vec2 offset = direction * distortion;

        totalOffset += offset / aspect;
    }

    vec2 distortedCoord = clamp(
        uv + totalOffset,
        vec2(0.001),
        vec2(0.999)
    );

    finalColor = texture(texture0, distortedCoord) * fragColor;
}
