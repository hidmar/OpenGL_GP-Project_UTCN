#version 410 core

in vec2 fUV;
out vec4 fColor;

uniform sampler2D uHudTex;
uniform float uAlpha;

void main()
{
    vec4 texel = texture(uHudTex, fUV);
    fColor = vec4(texel.rgb, texel.a * uAlpha);
}
