#version 450

layout(set = 0, binding = 0) uniform FrameUBO {
    mat4  view;
    mat4  proj;
    mat4  viewProj;
    vec4  cameraPos;
    vec2  resolution;
    float time;
    float deltaTime;
} frame;

layout(location = 0) in  vec3  vNormal;
layout(location = 1) in  vec2  vUV;
layout(location = 2) in  vec3  vWorldPos;
layout(location = 3) in  float vPulse;
layout(location = 0) out vec4  outColor;

// ---- the beat clock (same block in beatPulse.vert and beatTunnel.frag) ----------------------
const float BPM = 124.0;
float beats() { return frame.time * BPM / 60.0; }
float kick()  { return exp(-fract(beats()) * 7.0); }
float snare() { return exp(-fract((beats() - 1.0) * 0.5) * 12.0); }
float hihat() { return exp(-fract(beats() * 2.0 + 0.5) * 10.0); }
// --------------------------------------------------------------------------------------------

// Inigo Quilez's cosine palette: smooth neon colors from one number
vec3 palette(float t) { return 0.5 + 0.5 * cos(6.28318 * (t + vec3(0.0, 0.33, 0.67))); }

void main()
{
    vec3  n     = normalize(vNormal);
    vec3  toEye = normalize(frame.cameraPos.xyz - vWorldPos);
    float bar   = floor(beats() / 4.0);                             // changes every 4 beats

    // Base color: shifts hue every bar, bands across the surface follow the equalizer
    vec3  col   = palette(bar * 0.17 + vUV.x * 0.25);
    float light = 0.25 + 0.75 * max(dot(n, normalize(vec3(0.4, 1.0, 0.3))), 0.0);

    // Pushed-out parts glow brighter; the whole mesh flashes on the kick
    vec3  surface = col * light * (0.35 + 0.9 * vPulse) + col * 0.6 * kick();

    // Hot rim (Fresnel), kicked by the snare
    float rim   = pow(1.0 - max(dot(n, toEye), 0.0), 3.0);
    vec3  rimCol = vec3(1.0, 0.3, 0.8) * rim * (0.6 + 2.0 * snare());

    // Thin bright lines between the 16 equalizer bands, lit by the hihat
    float distToEdge = abs(fract(vUV.x * 16.0) - 0.5);              // 0.5 at a band edge, 0 in the middle
    float line  = smoothstep(0.42, 0.5, distToEdge);
    vec3  lines = vec3(0.6, 1.0, 1.0) * line * (0.15 + 1.5 * hihat());

    outColor = vec4(surface + rimCol + lines, 1.0);
}