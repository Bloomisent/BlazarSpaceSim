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
    vec2 aspectCorrection = vec2(aspectRatio, 1.0);

    // Depth of the object currently occupying this pixel.
    float originalDepth = LinearizeDepth(
        texture(depthTexture, fragTexCoord).r
    );

    vec2 totalOffset = vec2(0.0);

    for (int i = 0; i < lensCount; i++)
    {
        if (
            isBehindCamera[i] == 1 ||
            lensScreenPos[i].x < -0.5 ||
            lensScreenPos[i].x > 1.5 ||
            lensScreenPos[i].y < -0.5 ||
            lensScreenPos[i].y > 1.5
        )
        {
            continue;
        }

        float epsilon = max(
            0.01,
            lensViewDepth[i] * 0.0001
        );

        // Do not distort objects in front of the black hole.
        if (originalDepth + epsilon < lensViewDepth[i])
            continue;

        vec2 delta =
            (fragTexCoord - lensScreenPos[i]) *
            aspectCorrection;

        float dist = length(delta);

        // Avoid undefined normalization at the lens centre.
        if (dist < 0.0001)
            continue;

        float radius = max(lensRadius[i], 0.0001);

        // The actual event horizon is handled by 3D geometry.
        if (dist < radius)
            continue;

        float distanceFromHorizon = dist - radius;

        // Give the lens a wider, radius-dependent influence.
        float influenceRange = max(radius * 3.0, 0.04);

        float falloff = exp(
            -distanceFromHorizon / influenceRange
        );

        // Radial gravitational distortion.
        float factor = lensingStrength * falloff;

        vec2 lensOffset =
            normalize(delta) * factor / aspectCorrection;

        // Test this lens's contribution independently.
        vec2 candidateCoord = clamp(
            fragTexCoord - totalOffset - lensOffset,
            vec2(0.001),
            vec2(0.999)
        );

        float sampledDepth = LinearizeDepth(
            texture(depthTexture, candidateCoord).r
        );

        // Reject only this lens's contribution if it
        // would pull a foreground object into the image.
        if (sampledDepth + epsilon < lensViewDepth[i])
            continue;

        totalOffset += lensOffset;
    }

    vec2 distortedCoord = clamp(
        fragTexCoord - totalOffset,
        vec2(0.001),
        vec2(0.999)
    );

    finalColor = texture(texture0, distortedCoord) * fragColor;
}
