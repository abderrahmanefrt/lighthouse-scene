#version 330 core

in vec3 vPos;
in vec3 vNormal;
in vec2 vTexture;

out vec4 color;

uniform sampler2D ourTexture;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 viewPos;

// Eclairement de Phong (ambiante + diffuse + speculaire) + texture
void main()
{
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(lightPos - vPos);
    vec3 viewDir = normalize(viewPos - vPos);
    vec3 reflectDir = reflect(-lightDir, normal);

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = diff > 0.0 ? pow(max(dot(viewDir, reflectDir), 0.0), 50.0) : 0.0;

    vec3 base = texture(ourTexture, vTexture).rgb;
    color = vec4(lightColor * ((0.3 + 0.7 * diff) * base + 0.4 * spec), 1.0);
}
