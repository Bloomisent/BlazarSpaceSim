#version 330

in vec3 fragPosition;
uniform samplerCube environmentMap;
out vec4 finalColor;

void main()
{
    // Sample the cubemap using the 3D direction vector
    vec3 color = texture(environmentMap, fragPosition).rgb;
    finalColor = vec4(color, 1.0);
}
