#version 450

layout(location = 0) in  vec2 vUV;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Push {
    float time;   // seconds since start
} pc;

// ---------------------------------------------------------------------------------------------
// SIGNED DISTANCE FUNCTIONS (SDFs): "how far is point p from the surface?"
//   > 0 outside, 0 on the surface, < 0 inside
// ---------------------------------------------------------------------------------------------
float sdSphere(vec3 p, float radius) { return length(p) - radius; }
float sdPlane (vec3 p, float height) { return p.y - height; }          // a flat floor at y = height

// The whole scene: the distance to the CLOSEST object
float map(vec3 p)
{
    vec3  spherePos = vec3(0.0, 0.3 + 0.3 * sin(pc.time * 2.0), 0.0);  // bouncing up and down
    float sphere    = sdSphere(p - spherePos, 0.6);                     // "p - center" = move the sphere
    float floor_    = sdPlane(p, -0.6);
    return min(sphere, floor_);                                         // min = union of both shapes
}

// The surface normal = the direction in which the distance grows fastest (the gradient)
vec3 calcNormal(vec3 p)
{
    const vec2 e = vec2(0.001, 0.0);
    return normalize(vec3(map(p + e.xyy) - map(p - e.xyy),
                          map(p + e.yxy) - map(p - e.yxy),
                          map(p + e.yyx) - map(p - e.yyx)));
}

// RAYMARCHING ("sphere tracing"): step along the ray by the distance to the nearest surface.
// That step can never overshoot, because nothing is closer than that distance.
float raymarch(vec3 ro, vec3 rd)
{
    float t = 0.0;                          // how far along the ray we are
    for (int i = 0; i < 100; i++) {
        float d = map(ro + rd * t);         // distance from the current point to the scene
        if (d < 0.001) return t;            // close enough: we hit something
        t += d;                             // safe to jump this far
        if (t > 20.0) break;                // flew off into the sky
    }
    return -1.0;                            // missed
}

// Soft shadow: march from the surface toward the light; near-misses darken softly
float softShadow(vec3 ro, vec3 rd)
{
    float res = 1.0;
    float t   = 0.02;
    for (int i = 0; i < 40; i++) {
        float d = map(ro + rd * t);
        if (d < 0.001) return 0.0;          // blocked: full shadow
        res = min(res, 8.0 * d / t);        // how close did the ray pass to something?
        t  += d;
        if (t > 10.0) break;
    }
    return clamp(res, 0.0, 1.0);
}

void main()
{
    // 1. A camera ray for this pixel
    vec2 p  = vUV * 2.0 - 1.0;              // -1..1
    p.y     = -p.y;                         // UV v points down, 3D y points up
    vec3 ro = vec3(0.0, 0.4, 3.0);          // ray origin = camera position
    vec3 rd = normalize(vec3(p, -1.6));     // ray direction: through this pixel, into the screen (-z)

    // 2. March
    vec3  sky = mix(vec3(0.55, 0.65, 0.9), vec3(0.15, 0.2, 0.45), p.y * 0.5 + 0.5);
    vec3  col = sky;
    float t   = raymarch(ro, rd);

    // 3. Shade the hit point
    if (t > 0.0) {
        vec3  pos     = ro + rd * t;
        vec3  n       = calcNormal(pos);
        vec3  toLight = normalize(vec3(0.6, 0.8, 0.4));

        float diffuse = max(dot(n, toLight), 0.0);
        float shadow  = softShadow(pos + n * 0.002, toLight);
        bool  isFloor = pos.y < -0.59;

        vec3 albedo = isFloor
            ? vec3(0.35) + 0.25 * mod(floor(pos.x * 2.0) + floor(pos.z * 2.0), 2.0)   // checker floor
            : vec3(0.95, 0.35, 0.25);                                                 // red sphere

        col = albedo * (0.15 + diffuse * shadow);
        col = mix(col, sky, 1.0 - exp(-0.02 * t * t));                                // distance fog
    }

    outColor = vec4(col, 1.0);
}