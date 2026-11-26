#version 450

layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Push {
    float time;   // seconds since start, sent by vkCmdPushConstants every frame
} pc;

// A smooth rainbow palette: feed it any number, get a color. (Technique by Inigo Quilez)
vec3 palette(float t)
{
    vec3 a = vec3(0.5);                    // brightness (center)
    vec3 b = vec3(0.5);                    // contrast (how far it swings)
    vec3 c = vec3(1.0);                    // how many color cycles per 1.0 of t
    vec3 d = vec3(0.00, 0.33, 0.67);       // phase shift per channel -> R, G, B peak at different t
    return a + b * cos(6.28318 * (c * t + d));
}

void main()
{
    vec2  p = vUV * 2.0 - 1.0;             // remap UV 0..1 -> -1..1, so (0,0) is the CENTER
    float t = pc.time;

    // Plasma = several sine waves moving in different directions, added together
    float v = sin(p.x * 4.0 + t)                       // horizontal waves
            + sin(p.y * 4.0 + t * 1.3)                 // vertical waves
            + sin((p.x + p.y) * 3.0 + t * 0.7)         // diagonal waves
            + sin(length(p) * 6.0 - t * 2.0);          // circular waves from the center

    // v is roughly -4..4 -> squash it, and slowly shift the palette over time
    outColor = vec4(palette(v * 0.25 + t * 0.1), 1.0);
}