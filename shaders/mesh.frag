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

layout(location = 0) in  vec3 vNormal;
layout(location = 1) in  vec2 vUV;
layout(location = 0) out vec4 outColor;

void main()
{
    // Normal debug view: direction x,y,z (-1..1) -> color r,g,b (0..1)
    vec3 n = normalize(vNormal);
    outColor = vec4(n * 0.5 + 0.5, 1.0) * (0.75 + 0.25 * sin(frame.time * 4.0));
}
