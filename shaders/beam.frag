#version 330 core
// Faisceau visible dans la brume : cone dessine en melange additif
in vec3 vPos;
in vec3 vLocal;
in vec3 vNormal;
out vec4 color;

#include "common.glsl"

void main()
{
    vec3 V = normalize(viewPos - vPos);
    float edge = pow(abs(dot(normalize(vNormal), V)), 1.6);   // bords doux
    float d = distance(vPos, lampPos);
    float fade = exp(-d * 0.045) * smoothstep(52.0, 30.0, d);
    float mist = 0.65 + 0.7 * fbm(vPos.xz * 0.25 + vec2(time * 0.5, vPos.y * 0.3));
    color = vec4(LAMP_COLOR * lampOn * edge * fade * mist * 0.42, 1.0);
}
