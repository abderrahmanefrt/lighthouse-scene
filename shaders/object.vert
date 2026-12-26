#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

out vec3 vPos;
out vec3 vLocal;
out vec3 vNormal;

uniform mat4 Model;
uniform mat4 ViewProjection;

void main()
{
    vec4 world = Model * vec4(aPosition, 1.0);
    vPos = world.xyz;
    vLocal = aPosition;
    vNormal = mat3(transpose(inverse(Model))) * aNormal;
    gl_Position = ViewProjection * world;
}
