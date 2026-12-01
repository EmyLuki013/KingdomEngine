#version 120

attribute vec3 aPos;
attribute vec2 aTexCoord;

varying vec2 TexCoord;

uniform mat4 transform;
uniform vec4 textureRect;

void main()
{
    gl_Position = transform * vec4(aPos, 1.0);
    TexCoord = textureRect.xy + aTexCoord * textureRect.zw;
}
