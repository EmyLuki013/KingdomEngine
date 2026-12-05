#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 viewProjection;
uniform mat4 model;
uniform mat3 normalTransform;

out vec3 WorldNormal;

void main()
{
    gl_Position = viewProjection * model * vec4(aPos, 1.0);
    WorldNormal = normalize(normalTransform * aNormal);
}
