#version 330 core

in vec3 vPos;
in vec3 vNormal;
in float vCrest;
out vec4 color;

#include "common.glsl"

uniform vec2 boatPos;
uniform vec2 boatDir;
uniform float boatWake;
uniform vec3 rocks[11];   // x, z, rayon des rochers (recif puis ile)

// Gradient exact du bruit (evite 3 evaluations par differences finies)
vec2 noiseGradient(vec2 p)
{
    vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f), du = 6.0 * f * (1.0 - f);
    float a = hash(i), b = hash(i + vec2(1, 0)), c = hash(i + vec2(0, 1)), d = hash(i + vec2(1, 1));
    return du * (vec2(b - a, c - a) + (a - b - c + d) * u.yx);
}

// Pente des petites rides : somme d'octaves tournees qui defilent
vec2 rippleSlope(vec2 p, int octaves)
{
    mat2 m = mat2(1.0);
    float amp = 0.55, sign = 1.0;
    vec2 g = vec2(0);
    for (int i = 0; i < octaves; ++i)
    {
        vec2 q = m * p + sign * time * vec2(0.5, 0.4);
        g += amp * transpose(m) * noiseGradient(q);
        m = mat2(1.6, 1.2, -1.2, 1.6) * m;
        amp *= 0.52;
        sign = -sign;
    }
    return g;
}

void main()
{
    vec3 V = viewPos - vPos;
    float dist = length(V);
    V /= dist;

    // Petites rides ajoutees a la normale, attenuees au loin contre le scintillement
    vec2 g = rippleSlope(vPos.xz, dist < 40.0 ? 4 : 3);
    vec3 N = normalize(normalize(vNormal) - vec3(g.x, 0, g.y) * 0.28 / (1.0 + dist * 0.02));

    // Ecume : cretes, contour des rochers, sillage du bateau
    float tex = fbm(vPos.xz * 1.7 + 0.25 * time);
    float foam = smoothstep(0.17, 0.34, vCrest + 0.25 * (tex - 0.5)) * 0.7;
    for (int i = 0; i < 11; ++i)
    {
        float d = distance(vPos.xz, rocks[i].xy) - rocks[i].z;
        foam += smoothstep(1.6, 0.0, d + 1.6 * (tex - 0.5)) * 0.8;
    }
    vec2 r = vPos.xz - boatPos;
    float behind = -dot(r, boatDir) + 3.0;
    float side = abs(dot(r, vec2(-boatDir.y, boatDir.x)));
    float width = 0.8 + 0.22 * max(behind, 0.0);
    float edge = exp(-pow((side - width) * 1.6, 2.0)) + 0.5 * step(side, width);
    foam += boatWake * smoothstep(0.0, 2.0, behind) * exp(-behind * 0.11) * edge * smoothstep(0.25, 0.65, tex);
    foam = clamp(foam, 0.0, 1.0) * smoothstep(0.2, 0.6, tex + 0.15);

    // Reflet du ciel (Fresnel) + reflet de la lune
    float fresnel = 0.03 + 0.97 * pow(1.0 - max(dot(N, V), 0.0), 5.0);
    vec3 R = reflect(-V, N);
    R.y = abs(R.y);
    vec3 deep = vec3(0.004, 0.018, 0.026);
    vec3 c = mix(deep, skyColor(R), fresnel);
    c += MOON_COLOR * 3.0 * pow(max(dot(R, moonDir), 0.0), 260.0);

    vec3 foamColor = vec3(0.75, 0.82, 0.85);
    vec3 light = vec3(0.05, 0.065, 0.09) + 0.12 * MOON_COLOR + flash * 0.2;

    // Phare
    vec3 L = normalize(lampPos - vPos);
    float beam = beamLight(vPos, 0.0012);
    c += LAMP_COLOR * beam * (vec3(0.022, 0.040, 0.038) * (0.5 + max(dot(N, L), 0.0))
                              + 1.3 * pow(max(dot(R, L), 0.0), 60.0));
    light += LAMP_COLOR * beam * 0.35;

    // Lanterne du bateau
    vec3 B = boatLightPos - vPos;
    float bd = dot(B, B);
    B = normalize(B);
    c += boatLightColor * (0.02 + 2.0 * pow(max(dot(R, B), 0.0), 60.0)) / (1.0 + bd * 0.06);
    light += 0.5 * boatLightColor / (1.0 + bd * 0.15);

    c = mix(c, foamColor * light, foam);
    color = vec4(applyFog(c, vPos), 1.0);
}
