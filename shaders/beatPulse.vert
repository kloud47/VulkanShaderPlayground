#version 450

// A mesh that dances to a (fake) 124 BPM beat:
//   kick  -> the whole mesh punches outward + squashes like a speaker cone
//   snare -> a ripple runs up the surface
//   hihat -> 16 "equalizer" bands around the mesh jump to random heights

layout(set = 0, binding = 0) uniform FrameUBO {
    mat4  view;
    mat4  proj;
    mat4  viewProj;
    vec4  cameraPos;
    vec2  resolution;
    float time;
    float deltaTime;
} frame;

layout(push_constant) uniform Push {
    mat4 model;
} pc;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inTangent;

layout(location = 0) out vec3  vNormal;
layout(location = 1) out vec2  vUV;
layout(location = 2) out vec3  vWorldPos;
layout(location = 3) out float vPulse;     // how far this vertex got pushed (0..1), for coloring

// ---- the beat clock (same block in beatPulse.frag and beatTunnel.frag) ----------------------
const float BPM = 124.0;
float beats() { return frame.time * BPM / 60.0; }                    // beats since start: 0,1,2,...
float kick()  { return exp(-fract(beats()) * 7.0); }                 // 1.0 on every beat, fades fast
float snare() { return exp(-fract((beats() - 1.0) * 0.5) * 12.0); }   // beats 2 and 4 of each bar
float hihat() { return exp(-fract(beats() * 2.0 + 0.5) * 10.0); }    // the "and" between beats
float hash(float n) { return fract(sin(n * 127.1) * 43758.5453); }   // cheap random 0..1
// --------------------------------------------------------------------------------------------

void main()
{
    vec3 p = inPosition;

    // 1. KICK: everything pushes out along its normal
    float push = 0.10 * kick();

    // 2. SNARE: a wave travelling up the mesh (y), strongest right after the hit
    float ripple = 0.04 * snare() * sin(p.y * 14.0 - frame.time * 12.0);

    // 3. HIHAT EQUALIZER: split the mesh into 16 bands around u; each band gets a new
    //    random level every half beat, so the surface looks like a spinning spectrum
    float band  = floor(inUV.x * 16.0);
    float level = hash(band * 13.0 + floor(beats() * 2.0));
    float eq    = 0.08 * level * hihat();

    float total = push + ripple + eq;
    p += inNormal * total;

    // 4. SQUASH & STRETCH on the kick: flatter and wider for a moment, like a bouncing ball
    p *= vec3(1.0 + 0.08 * kick(), 1.0 - 0.10 * kick(), 1.0 + 0.08 * kick());

    vec4 worldPos = pc.model * vec4(p, 1.0);
    gl_Position   = frame.viewProj * worldPos;
    vNormal       = mat3(pc.model) * inNormal;   // not re-derived after displacement: fine for small pushes
    vUV           = inUV;
    vWorldPos     = worldPos.xyz;
    vPulse        = clamp(total / 0.15, 0.0, 1.0);
}