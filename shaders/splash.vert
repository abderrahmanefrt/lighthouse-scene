#version 330 core
// Gerbes d'eau au moment du choc : trajectoires balistiques
uniform mat4 ViewProjection;
uniform vec3 origin;
uniform float age;
uniform float pixelScale;
out float vAlpha;

float h(float n) { return fract(sin(n) * 43758.5453); }

void main()
{
    float id = float(gl_VertexID);
    float a = 6.2831853 * h(id + 0.3), r = 0.5 + 3.5 * h(id * 1.9 + 0.7);
    vec3 v = vec3(cos(a) * r, 4.0 + 7.0 * h(id * 2.7 + 0.2), sin(a) * r);
    float t = age - 0.6 * h(id * 3.1);
    vec3 p = origin + v * t - vec3(0, 4.9 * t * t, 0);
    vAlpha = t > 0.0 && p.y > -0.5 ? 1.0 - t / 2.5 : 0.0;
    gl_Position = ViewProjection * vec4(p, 1.0);
    gl_PointSize = pixelScale * (0.12 + 0.2 * h(id * 5.3)) / gl_Position.w;
}
