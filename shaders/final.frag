#version 330 core
// Image finale : halo (bloom), tone mapping ACES, gamma, vignettage
in vec2 vUV;
out vec4 color;
uniform sampler2D scene;
uniform sampler2D bloom;

void main()
{
    vec3 c = (texture(scene, vUV).rgb + 0.5 * texture(bloom, vUV).rgb) * 1.5;
    c = clamp(c * (2.51 * c + 0.03) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0);
    c = pow(c, vec3(1.0 / 2.2));
    vec2 q = vUV - 0.5;
    color = vec4(c * (1.0 - 0.55 * dot(q, q)), 1.0);
}
