#version 440

layout (local_size_x = 16, local_size_y = 16) in;

struct Data {
    vec2 pos; // ndc
    vec2 angles;
    vec2 ws;
    vec2 angleps;
    vec2 wps;
    float diff;
    float _pad;
};

uniform uint WIDTH;
uniform uint HEIGHT;

const float dt = 0.01;
const float g = 10000; // might have to tweak
const bool damp = true;
const float damping = 1.00; // no damping

const float m1 = 0.1;
const float m2 = 0.1;

const float L1 = 200;
const float L2 = 200;

const float PI = 3.141592653589;

layout (binding = 0) buffer pendulums_buffer {
    Data datas[];
};

vec2 mod(vec2 p, float b) {
    return p - (b * floor(p/b));
}

vec2 accelerations(vec2 angles, vec2 ws) {
    float theta1 = angles.x;
    float theta2 = angles.y;

    float theta1_v = ws.x;
    float theta2_v = ws.y;

    float delta = theta1 - theta2;
    float cos2d = cos(2 * delta);
    float denom_common = (2 * m1 + m2 - m2 * cos2d);

    float denom1 = L1 * denom_common;
    float denom2 = L2 * denom_common;

    if (denom1 == 0 || denom2 == 0) {
        return vec2(0, 0);
    }

    // alpha1 numerator (matches standard formula)
    float a1_num =
    -g * (2 * m1 + m2) * sin(theta1)
    - m2 * g * sin(theta1 - 2 * theta2)
    - 2 * sin(delta) * m2 * (theta2_v * theta2_v * L2 + theta1_v * theta1_v * L1 * cos(delta));
    float alpha1 = a1_num / denom1;

    // alpha2 numerator: 2*sin(delta) * ( ... whole parenthesis ... )
    float inner = theta1_v * theta1_v * L1 * (m1 + m2)
    + g * (m1 + m2) * cos(theta1)
    + theta2_v * theta2_v * L2 * m2 * cos(delta);

    float alpha2 = (2 * sin(delta) * inner) / denom2;

    return vec2(alpha1, alpha2);
}

void main() {
    ivec2 p = ivec2(gl_GlobalInvocationID.xy);
    uint i = p.y * (WIDTH + 1) + p.x;
    struct Data data = datas[i];

    vec2 accels = accelerations(data.angles, data.ws);
    data.ws += accels * dt;
    data.angles += data.ws * dt;

    vec2 accelps = accelerations(data.angleps, data.wps);
    data.wps += accelps * dt;
    data.angleps += data.wps * dt;

    if (damping > 0) {
        data.ws *= damping;
        data.wps *= damping;
    }

    data.diff += (abs(data.angles.x - data.angleps.x) + abs(data.angles.y - data.angleps.y));

    datas[i] = data;
}
