#version 330 core
// Flou gaussien separable. Premiere passe : ne garde que les zones lumineuses.
in vec2 vUV;
out vec4 color;
uniform sampler2D image;
uniform vec2 direction;
uniform int extractBright;

vec3 fetch(vec2 uv)
{
    vec3 c = texture(image, uv).rgb;
    return extractBright == 1 ? min(max(c - 0.7, 0.0), vec3(8.0)) : c;
}

void main()
{
    float w[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);
    vec2 s = direction / vec2(textureSize(image, 0));
    vec3 c = fetch(vUV) * w[0];
    for (int i = 1; i < 5; ++i)
        c += (fetch(vUV + s * float(i)) + fetch(vUV - s * float(i))) * w[i];
    color = vec4(c, 1.0);
}
