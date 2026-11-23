#version 450

layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outColor;


void main()
{
    // UV debug view: u -> red, v -> green.
    // Top-left (0,0) black, top-right (1,0) red, bottom-left (0,1) green, bottom-right (1,1) yellow.
    outColor = vec4(vUV, 0.0, 1.0);
}