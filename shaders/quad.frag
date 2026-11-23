#version 450

layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Push {
    float time;   // seconds since start, sent by vkCmdPushConstants every frame
} pc;

void main()
{
    vec2  p = vUV * 2.0 - 1.0;             // -1..1, center = (0,0)
    float t = pc.time;

    // Polar coordinates: describe each pixel by ANGLE around the center and DISTANCE from it
    float angle  = atan(p.y, p.x);         // -PI..PI
    float radius = length(p);              // 0 at the center

    // Tunnel mapping: angle wraps around the walls, 1/radius = depth (center = infinitely far)
    vec2 tunnelUV;
    tunnelUV.x = angle / 6.28318 + t * 0.05;   // around the wall (+ slow spin)
    tunnelUV.y = 0.3 / radius + t * 0.8;       // into the tunnel (+ flying forward)

    // A checkerboard on the tunnel walls (same idea as the 2.3 exercise, in tunnel space)
    vec2  cell    = floor(tunnelUV * vec2(16.0, 4.0));
    float checker = mod(cell.x + cell.y, 2.0);

    vec3 wall = mix(vec3(0.05, 0.0, 0.15), vec3(0.2, 0.9, 1.0), checker);   // dark purple / cyan
    wall *= smoothstep(0.0, 0.6, radius);                                     // fog: dark in the distance

    outColor = vec4(wall, 1.0);
}