#version 120

varying vec2 TexCoord;
uniform sampler2D texture1;

void main()
{
    vec4 color = texture2D(texture1, TexCoord);
    if (color.a <= 0.0)
        discard;
    gl_FragColor = color;
}
