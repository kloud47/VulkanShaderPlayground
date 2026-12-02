#version 450

// set 0, binding 0: per-frame data (must match struct FrameUBO in renderer/ShaderTypes.h)
layout(set = 0, binding = 0) uniform FrameUBO {
    mat4  view;
    mat4  proj;
    mat4  viewProj;
    vec4  cameraPos;
    vec2  resolution;
    float time;
    float deltaTime;
} frame;

// per draw (must match struct MeshPushConstants)
layout(push_constant) uniform Push {
    mat4 model;
} pc;

// per vertex (must match renderer/Vertex.h)
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inTangent;

layout(location = 0) out vec3 vNormal;   // world-space normal
layout(location = 1) out vec2 vUV;
layout(location = 2) out vec3 vWorldPos;   // world-space position (for view direction)

void main()
{
    vec4 worldPos = pc.model * vec4(inPosition, 1.0);   // object -> world
    gl_Position   = frame.viewProj * worldPos;          // world  -> clip
    vNormal       = mat3(pc.model) * inNormal;          // rotate the normal with the object
    vUV           = inUV;
    vWorldPos     = worldPos.xyz;
}
