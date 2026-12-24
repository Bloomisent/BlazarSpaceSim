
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

    bool affectedByLens[MAX_LENSES];

    for (int i = 0; i < MAX_LENSES; i++)
        affectedByLens[i] = false;

    for (int i = 0; i < lensCount; i++)
    {
        if (isBehindCamera[i] == 1 ||
            lensScreenPos[i].x < -0.5 ||
            lensScreenPos[i].x > 1.5 ||
            lensScreenPos[i].y < -0.5 ||
            lensScreenPos[i].y > 1.5)
        {
            continue;
        }

        // Foreground objects must not be distorted by this black hole.
        float epsilon = max(0.01, lensViewDepth[i] * 0.0001);

        if (originalDepth + epsilon < lensViewDepth[i])
            continue;

        vec2 delta =
            (fragTexCoord - lensScreenPos[i]) * aspectCorrection;

        float dist = length(delta);

        // Avoid an undefined normalize() at the lens centre.
        if (dist < 0.0001)
            continue;

        // Pixels inside the horizon are handled by the actual 3D geometry.
        if (dist < lensRadius[i])
            continue;

        float distanceFromHorizon = dist - lensRadius[i];

        float falloff = exp(-distanceFromHorizon * 12.0);

        float factor = lensingStrength * falloff;

        totalOffset +=
            normalize(delta) * factor / aspectCorrection;

        affectedByLens[i] = true;
    }

    vec2 distortedCoord = clamp(
        fragTexCoord - totalOffset,
        vec2(0.001),
        vec2(0.999)
    );

    // Check whether the displaced sample belongs to a foreground object.
    float sampledDepth = LinearizeDepth(
        texture(depthTexture, distortedCoord).r
    );

    for (int i = 0; i < lensCount; i++)
    {
        if (!affectedByLens[i])
            continue;

        float epsilon = max(0.01, lensViewDepth[i] * 0.0001);

        if (sampledDepth + epsilon < lensViewDepth[i])
        {
            // Do not pull foreground objects into the distorted image.
            distortedCoord = fragTexCoord;
            break;
        }
    }

    float depth = texture(depthTexture, fragTexCoord).r;
    finalColor = vec4(vec3(depth), 1.0);
}
