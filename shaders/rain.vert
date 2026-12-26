#version 330 core
// Pluie sans buffer : chaque goutte (2 sommets) est calculee depuis gl_VertexID
uniform mat4 ViewProjection;
uniform vec3 viewPos;
uniform float time;

float h(float n) { return fract(sin(n) * 43758.5453); }

void main()
{
    float id = float(gl_VertexID / 2);
    vec3 box = vec3(36.0, 22.0, 36.0);
    vec3 velocity = vec3(4.0, -24.0, 1.5);
    vec3 p = vec3(h(id + 0.1), h(id * 1.7 + 0.5), h(id * 2.3 + 0.9)) * box + velocity * time;
    p = mod(p - viewPos, box) - 0.5 * box + viewPos;      // la boite suit la camera
    if ((gl_VertexID & 1) == 1)
        p += velocity * 0.022;
    gl_Position = ViewProjection * vec4(p, 1.0);
}
