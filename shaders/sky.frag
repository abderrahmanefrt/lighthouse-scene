#version 330 core

in vec2 vUV;
out vec4 color;

#include "common.glsl"

uniform mat4 InverseViewProjection;

void main()
{
    vec4 far = InverseViewProjection * vec4(vUV * 2.0 - 1.0, 1.0, 1.0);
    vec3 d = normalize(far.xyz / far.w - viewPos);
    vec3 c = skyColor(d);

    if (d.y > 0.0)
    {
        vec2 plane = d.xz / (d.y + 0.12);
        float clouds = smoothstep(0.42, 0.75, fbm(plane * 1.3 + time * 0.012));

        // Etoiles : une par cellule choisie au hasard
        vec2 cell = vec2(atan(d.z, d.x) * 110.0, asin(d.y) * 110.0);
        vec2 id = floor(cell);
        float star = step(0.965, hash(id)) * smoothstep(0.20, 0.0, length(fract(cell) - 0.5));
        c += star * (0.4 + 0.3 * sin(time * 2.0 + hash(id.yx) * 40.0)) * (1.0 - clouds) * smoothstep(0.03, 0.3, d.y);

        // Lune
        float m = dot(d, moonDir);
        float disc = smoothstep(0.99925, 0.99940, m);
        c += disc * vec3(1.7, 1.75, 1.8) * (0.75 + 0.35 * fbm(d.xy * 60.0)) * (1.0 - 0.6 * clouds);

        vec3 cloudColor = vec3(0.017, 0.022, 0.034) + MOON_COLOR * 0.35 * pow(max(m, 0.0), 12.0)
                        + flash * vec3(0.22, 0.25, 0.34);
        c = mix(c, cloudColor, clouds * 0.75 * smoothstep(0.0, 0.18, d.y));
    }
    color = vec4(c, 1.0);
}
