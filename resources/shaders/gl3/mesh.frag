#version 330 core

in vec3 WorldNormal;
out vec4 FragColor;

uniform vec3 baseColor;

void main()
{
    vec3 lightDirection = normalize(vec3(-0.4, 0.8, 0.5));
    float diffuse = max(dot(normalize(WorldNormal), lightDirection), 0.0);
    float lighting = 0.25 + 0.75 * diffuse;
    FragColor = vec4(baseColor * lighting, 1.0);
}
