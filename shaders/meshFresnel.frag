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
layout(location = 2) in  vec3 vWorldPos;
layout(location = 0) out vec4 outColor;

void main()
{
	vec3  n       = normalize(vNormal);
    vec3  toEye   = normalize(frame.cameraPos.xyz - vWorldPos);   // from this pixel toward the camera
    float facing  = max(dot(n, toEye), 0.0);                      // 1 = faces the camera, 0 = edge-on
    float rim     = pow(1.0 - facing, 3.0);                       // bright where the surface turns away

    vec3 base    = vec3(0.05, 0.05, 0.12);
    vec3 rimCol  = vec3(0.2, 0.8, 1.0) * (0.75 + 0.25 * sin(frame.time * 3.0));   // pulsing cyan
    outColor = vec4(base + rimCol * rim, 1.0);
}