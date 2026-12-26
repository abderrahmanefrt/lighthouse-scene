#version 330 core

in vec3 vPos;
in vec3 vLocal;
in vec3 vNormal;
out vec4 color;

#include "common.glsl"

uniform vec3 baseColor;
uniform float emission;
uniform int material;   // 0 uni, 1 roche, 2 bandes du phare, 3 planches

void main()
{
    if (emission > 0.0)
    {
        color = vec4(applyFog(baseColor * emission, vPos), 1.0);
        return;
    }

    vec3 N = normalize(vNormal);
    vec3 V = normalize(viewPos - vPos);
    vec3 base = baseColor;
    float shine = 0.25;

    if (material == 1)
    {
        float n = fbm(vPos.xz * 1.3 + vPos.y * 0.9);
        base *= 0.55 + 0.9 * n;
        base = mix(base, vec3(0.10, 0.16, 0.07), smoothstep(0.75, 0.95, N.y) * smoothstep(1.4, 2.4, vPos.y));
        float wet = smoothstep(1.6, 0.3, vPos.y);   // roche mouillee pres de l'eau
        base *= 1.0 - 0.55 * wet;
        shine = 0.1 + 0.6 * wet;
    }
    else if (material == 2)
    {
        base = mod(floor((vLocal.y + 0.4) / 2.2), 2.0) < 0.5 ? vec3(0.62, 0.07, 0.05) : vec3(0.80, 0.78, 0.72);
        base *= 0.8 + 0.3 * fbm(vec2(atan(vLocal.z, vLocal.x) * 4.0, vLocal.y * 0.7));
    }
    else if (material == 3)
    {
        float plank = fract(vLocal.x * 3.0);
        base *= (0.75 + 0.4 * noise(vec2(floor(vLocal.x * 3.0) * 7.0, vLocal.z * 3.0)))
              * smoothstep(0.0, 0.08, plank);
    }

    // Phong : ambiante du ciel + lune + phare + lanterne
    vec3 c = base * mix(vec3(0.030, 0.036, 0.045), vec3(0.075, 0.095, 0.14), N.y * 0.5 + 0.5);
    c += base * flash * 0.25;

    vec3 R = reflect(-V, N);
    c += MOON_COLOR * (0.75 * base * max(dot(N, moonDir), 0.0)
                       + shine * pow(max(dot(R, moonDir), 0.0), 30.0));

    vec3 L = normalize(lampPos - vPos);
    float diff = max(dot(N, L), 0.0);
    if (diff > 0.0)
        c += LAMP_COLOR * beamLight(vPos + N * 0.05, 0.0006)
             * (base * diff + shine * 0.5 * pow(max(dot(R, L), 0.0), 40.0));

    vec3 B = boatLightPos - vPos;
    c += boatLightColor * base * max(dot(N, normalize(B)), 0.0) * 0.9 / (1.0 + dot(B, B) * 0.12);

    color = vec4(applyFog(c, vPos), 1.0);
}
