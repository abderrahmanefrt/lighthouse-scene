#version 330 core
in float vAlpha;
out vec4 color;
void main()
{
    float a = vAlpha * smoothstep(0.5, 0.1, length(gl_PointCoord - 0.5));
    if (a <= 0.0) discard;
    color = vec4(vec3(0.30, 0.35, 0.40) * a, 1.0);
}
