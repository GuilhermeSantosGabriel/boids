#version 330 core
in vec2 TexCoord;
out vec4 FragColor;
uniform sampler2D fishTexture;
void main()
{
    vec4 color = texture(fishTexture, TexCoord);
    if (color.a < 0.08) discard;
    FragColor = color;
}
