
#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

#define MAX_LENSES 8

uniform sampler2D texture0;

uniform vec2 lensScreenPos[MAX_LENSES];
uniform float lensRadius[MAX_LENSES];
uniform int lensCount;

uniform float lensingStrength;
uniform float aspectRatio;

out vec4 finalColor;

void main()
{
    vec2 uv = fragTexCoord;
    vec2 aspect = vec2(aspectRatio, 1.0);

    vec2 totalOffset = vec2(0.0);

    for (int i = 0; i < min(lensCount, MAX_LENSES); i++)
    {
        vec2 delta = (uv - lensScreenPos[i]) * aspect;
        float dist = length(delta);

        if (dist < 0.00001)
            continue;

        float radius = max(lensRadius[i], 0.00001);

        // No distortion inside the event horizon.
        if (dist <= radius)
            continue;

        float outsideDistance = dist - radius;

        // Wider gravitational influence beyond the horizon.
        float influenceRadius = radius * 20.0 + 0.025;

        float t = clamp(
            outsideDistance / influenceRadius,
            0.0,
            1.0
        );

        float falloff = (1.0 - t) * (1.0 - t);

        float distortion = lensingStrength * 0.002 * falloff;
        distortion = min(distortion, 0.025);

        vec2 direction = delta / dist;
        totalOffset += (direction * distortion) / aspect;
    }

    vec2 distortedUV = clamp(
        uv + totalOffset,
        vec2(0.001),
        vec2(0.999)
    );

    finalColor = texture(texture0, distortedUV) * fragColor;
}
