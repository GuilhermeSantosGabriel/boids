#version 330 core

layout (location = 0) in vec2 aLocalPosition;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 iPosition;
layout (location = 3) in float iAngle;
layout (location = 4) in float iScale;
layout (location = 5) in float iFlip;

uniform mat4 view;
uniform mat4 projection;
uniform vec3 cameraRight;
uniform vec3 cameraUp;

out vec2 TexCoord;

void main()
{
    // Mirror the fish horizontally when necessary.
    vec2 localPosition = aLocalPosition;
    vec2 texCoord = aTexCoord;

    if (iFlip > 0.5) {
        localPosition.x *= -1.0;
    }

    // Rotate the billboard.
    float c = cos(iAngle);
    float s = sin(iAngle);

    vec2 rotated = vec2(
        c * localPosition.x - s * localPosition.y,
        s * localPosition.x + c * localPosition.y
    ) * iScale;

    vec3 worldPosition =
        iPosition +
        cameraRight * rotated.x +
        cameraUp * rotated.y;

    gl_Position = projection * view * vec4(worldPosition, 1.0);

    TexCoord = texCoord;
}