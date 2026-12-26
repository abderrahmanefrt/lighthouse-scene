#include "waves.hpp"
#include <cmath>

using namespace glm;

const vec4 WAVES[WAVE_COUNT] = {
    vec4(0.894f, 0.447f, 0.50f, 29.0f),
    vec4(0.600f, -0.800f, 0.26f, 18.0f),
    vec4(0.949f, -0.316f, 0.18f, 11.0f),
    vec4(0.243f, 0.970f, 0.10f, 7.0f),
    vec4(-0.555f, 0.832f, 0.06f, 4.6f),
};

// Memes formules que shaders/water.vert
static vec3 displacement(vec2 base, float time)
{
    vec3 d(0.0f);
    for (const vec4& w : WAVES)
    {
        float k = 6.2831853f / w.w;
        float phase = k * (w.x * base.x + w.y * base.y) - std::sqrt(9.81f * k) * time;
        d.x += w.x * 0.8f * w.z * std::cos(phase);
        d.z += w.y * 0.8f * w.z * std::cos(phase);
        d.y += w.z * std::sin(phase);
    }
    return d;
}

float waterHeight(vec2 point, float time)
{
    // Les vagues de Gerstner deplacent aussi les points a l'horizontale :
    // on cherche le point de la grille qui arrive en (x, z)
    vec2 base = point;
    for (int i = 0; i < 3; ++i)
    {
        vec3 d = displacement(base, time);
        base = point - vec2(d.x, d.z);
    }
    return displacement(base, time).y;
}
