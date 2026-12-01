#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform float time;

float getRay(float x, float y, float slope, float phase)
{
    float center = 0.52
                 + (1.0 - y) * slope
                 + sin(y * 5.0 + time * 1.5 + phase) * 0.012;

    center += sin(time * 1.2 + phase) * 0.05;

    float width = mix(0.008, 0.045, 1.0 - y);

    float distanceFromCenter = abs(x - center);

    return exp(-pow(distanceFromCenter / width, 2.0));
}

void main()
{
    vec2 uv = TexCoord;

    // Background gradient
    vec3 bottomColor = vec3(0.003, 0.025, 0.065);
    vec3 topColor    = vec3(0.025, 0.18, 0.28);

    float gradient = smoothstep(0.0, 1.0, uv.y);
    vec3 color = mix(bottomColor, topColor, gradient);

    // God rays
    float rays = 0.0;

    // Moving ray positions
    float verticalOffset = 0.5;

    float y = uv.y - verticalOffset;

    rays += getRay(uv.x, y, -0.35, 0.0) * 0.8;
    rays += getRay(uv.x, y, -0.22, 1.0) * 0.6;
    rays += getRay(uv.x, y, -0.10, 2.0) * 0.9;
    rays += getRay(uv.x, y,  0.05, 3.0) * 0.7;
    rays += getRay(uv.x, y,  0.20, 4.0) * 0.8;
    rays += getRay(uv.x, y,  0.35, 5.0) * 0.6;

    // Fade rays toward the bottom.
    float depthFade = exp(-(1.0 - uv.y) * 1.8);

    // Slowly fluctuating brightness.
    float variation = 0.85 + 0.15 * sin(time * 0.8 + uv.y * 4.0);

    rays *= depthFade * variation;

    // Apply light
    vec3 rayColor = vec3(0.35, 0.75, 0.95);

    color += rayColor * rays * 0.22;

    FragColor = vec4(color, 1.0);
}