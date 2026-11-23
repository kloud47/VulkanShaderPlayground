#version 450

// Must match vertexAttributes() in renderer/Vertex.h
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inTangent;

layout(location = 0) out vec2 vUV;

void main()
{
    gl_Position = vec4(inPosition, 1.0);   // still clip space: no camera until Phase 3
    vUV         = inUV;
}
    