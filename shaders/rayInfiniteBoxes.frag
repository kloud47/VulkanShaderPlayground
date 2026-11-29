#version 450

layout(location = 0) in  vec2 vUV;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Push {
    mat4  mvp;
    float time;
} pc;

// 2D rotation matrix: rotate a vec2 by angle a (radians)
mat2 rot(float a)
{
    float c = cos(a), s = sin(a);
    return mat2(c, -s, s, c);
}

// Distance to a box centered at the origin with half-sizes b
float sdBox(vec3 p, vec3 b)
{
    vec3 q = abs(p) - b;
    return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0);
}

float map(vec3 p)
{
    // INFINITE REPETITION: fold space into 2x2x2 cells. Every cell sees the same box at its center.
    // One box in the code, infinitely many on screen, at the cost of one.
    vec3 q = mod(p + 1.0, 2.0) - 1.0;

    // Spin each box (rotate the space around it, not the box)
    q.xy *= rot(pc.time * 0.8);
    q.yz *= rot(pc.time * 0.5);

    return sdBox(q, vec3(0.3)) - 0.05;   // "- 0.05" rounds the corners
}

void main()
{
    vec2 p = vUV * 2.0 - 1.0;
    p.y    = -p.y;

    // Fly forward through the grid, gently swaying
    vec3 ro = vec3(sin(pc.time * 0.3) * 0.5, cos(pc.time * 0.25) * 0.5, -pc.time * 1.5);
    vec3 rd = normalize(vec3(p, -1.4));
    rd.xy  *= rot(pc.time * 0.1);         // slow camera roll

    float t     = 0.0;
    int   steps = 0;
    for (int i = 0; i < 120; i++) {
        float d = map(ro + rd * t);
        if (d < 0.001 || t > 30.0) break;
        t += d;
        steps = i;
    }

    // Shading trick: color by HOW MANY STEPS the ray needed (cheap "ambient occlusion" look)
    float glow = float(steps) / 120.0;
    vec3  col  = mix(vec3(0.9, 0.3, 0.8), vec3(0.2, 0.9, 1.0), glow) * (1.0 - glow);
    col       *= exp(-0.06 * t);          // fog: far boxes fade to black
    outColor   = vec4(col, 1.0);
}