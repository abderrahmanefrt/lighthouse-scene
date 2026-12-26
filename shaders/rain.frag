#version 330 core
out vec4 color;
uniform float flash;
void main() { color = vec4(vec3(0.045, 0.055, 0.07) * (1.0 + 4.0 * flash), 1.0); }
