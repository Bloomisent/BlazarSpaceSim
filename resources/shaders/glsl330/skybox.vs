#version 330

in vec3 vertexPosition;
uniform mat4 matProjection;
uniform mat4 matView;

out vec3 fragPosition;

void main()
{
    fragPosition = vertexPosition;

    // Remove translation from the view matrix so the skybox follows the camera
    mat4 rotView = mat4(mat3(matView));
    vec4 clipPos = matProjection * rotView * vec4(vertexPosition, 1.0);

    gl_Position = clipPos;
}
