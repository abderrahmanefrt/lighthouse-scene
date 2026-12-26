#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexture;

out vec3 vPos;
out vec3 vNormal;
out vec2 vTexture;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

void main()
{
    vec4 monde = Model * vec4(aPosition, 1.0);
    vPos = monde.xyz;
    vNormal = mat3(transpose(inverse(Model))) * aNormal;
    vTexture = aTexture;
    gl_Position = Projection * View * monde;
}
