#version 450

layout(location = 0) in  vec2 vUV;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Push {
    float time;   // seconds since start
} pc;

vec3 palette(float t)
{
    return 0.5 + 0.5 * cos(6.28318 * (t + vec3(0.00, 0.33, 0.67)));
}

void main()
{
    vec2  p = vUV * 2.0 - 1.0;             // -1..1, center = (0,0)
    float t = pc.time;
    float d = length(p);                   // distance from the center

    // sin(d * 20 - t * 3): rings that move OUTWARD over time (minus = outward)
    float wave = abs(sin(d * 20.0 - t * 3.0));

    // Glow trick: small / (distance + small) -> 1.0 right on the ring line, falls off quickly beside it
    float glow = 0.03 / (wave + 0.03);

    vec3 color = palette(d * 0.5 - t * 0.2) * glow;   // ring color shifts with distance and time
    color *= smoothstep(1.2, 0.2, d);                  // fade out toward the edges

    outColor = vec4(color, 1.0);
}