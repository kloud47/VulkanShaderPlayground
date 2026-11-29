#version 450

// Must match vertexAttributes() in renderer/Vertex.h
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inTangent;

// Must match struct PushConstants in Renderer.cpp
layout(push_constant) uniform Push {
    mat4  mvp;    // projection * view * model, computed on the CPU
    float time;
} pc;

layout(location = 0) out vec2 vUV;

void main()
{
    // object space -> clip space in ONE multiply
    gl_Position = pc.mvp * vec4(inPosition, 1.0);
    vUV         = inUV;
}
