#version 330 core

layout(location = 0) in vec3 aPosition;

out vec3 vPos;
out vec3 vNormal;
out float vCrest;

uniform mat4 ViewProjection;
uniform vec2 gridOffset;
uniform float waveTime;
uniform vec4 waves[5];   // direction (x, z), amplitude, longueur d'onde

// Vagues de Gerstner : memes formules que src/waves.cpp (le bateau flotte dessus)
void main()
{
    vec3 p = aPosition + vec3(gridOffset.x, 0.0, gridOffset.y);
    vec2 base = p.xz;
    vec3 n = vec3(0, 1, 0);
    for (int i = 0; i < 5; ++i)
    {
        float k = 6.2831853 / waves[i].w;
        float phase = k * dot(waves[i].xy, base) - sqrt(9.81 * k) * waveTime;
        float a = waves[i].z;
        p.xz += waves[i].xy * 0.8 * a * cos(phase);
        p.y += a * sin(phase);
        n.xz -= waves[i].xy * k * a * cos(phase);
        n.y -= 0.8 * k * a * sin(phase);
    }
    vPos = p;
    vNormal = n;
    vCrest = 1.0 - n.y;
    gl_Position = ViewProjection * vec4(p, 1.0);
}
