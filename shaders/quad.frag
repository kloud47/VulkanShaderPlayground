#version 450

layout(location = 0) in  vec2 vUV;
layout(location = 0) out vec4 outColor;

// Same block as the vertex shader (both stages see the same push constant data)
layout(push_constant) uniform Push {
    mat4  mvp;
    float time;
} pc;

void main()
{
    outColor = vec4(vUV, 0.0, 1.0);   // the UV debug view from 2.3
}
