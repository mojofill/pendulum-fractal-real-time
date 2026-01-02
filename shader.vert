#version 440

layout (location = 0) in vec2 pos;
layout (location = 1) in vec2 angles;
layout (location = 2) in vec2 ws;
layout (location = 3) in vec2 angleps;
layout (location = 4) in vec2 wps;
layout (location = 5) in float diff;

uniform int RENDER_DIFF;

out vec4 fcolor;

const float PI = 3.141592653589;

// map angle space to color space
vec4 angleToColor(vec2 angles) {
    vec2 uv = (angles + vec2(PI)) / (2.0 * PI);
    uv = clamp(uv, 0.0, 1.0);

    return vec4(
        uv.x,          // R
        uv.y,          // G
        1.0 - uv.y,    // B
        1.0            // A
    );
}

vec4 angleToColorStrong(vec2 angle) {
    // Base color mapping
    vec2 uv = (angle + vec2(PI)) / (2.0 * PI);
    uv = clamp(uv, 0.0, 1.0);

    vec3 base = vec3(
        1.0 - uv.x,
        1.0 - uv.y,
        uv.x
    );

    // Distance from center in angle space
    float d = length(angle) / (PI * sqrt(2.0));

    // Strong center emphasis
    // float w = pow(1.0 - clamp(d, 0.0, 1.0), 3.0);
    float w = exp(-50.0 * d * d); // controls much of the center is white

    // Blend toward white
    vec3 color = mix(base, vec3(1.0), w);

    return vec4(color, 1.0);
}

void main() {
    // (-pi, -pi) -> rgba(0.0, 0.0, 1.0, 1.0)
    // ( pi, -pi) -> rgba(1.0, 0.0, 1.0, 1.0)
    // ( pi,  pi) -> rgba(1.0, 1.0, 0.0, 1.0)
    // (-pi,  pi) -> rgba(0.0, 1.0, 0.0, 1.0)
    
    if (RENDER_DIFF == 1) {
        float d = diff/255.0f;
        fcolor = vec4(d, d, d, 1.0f);
    }
    else {
        fcolor = angleToColorStrong(angles);
    }
    gl_PointSize = 1.0;

    gl_Position = vec4(pos, 0.0, 1.0);
}