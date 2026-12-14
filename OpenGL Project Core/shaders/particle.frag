#version 410 core

in vec2 fUV;
in vec4 fParticleColor;
in float fSoftness;

out vec4 fColor;

void main()
{
    vec2 centered = fUV * 2.0 - 1.0;
    float r = length(centered);
    if (r > 1.0) discard;

    float radialFalloff = pow(1.0 - r, mix(1.8, 1.2, fSoftness));
    float alpha = fParticleColor.a * radialFalloff;
    vec3 rgb = fParticleColor.rgb;
    fColor = vec4(rgb, alpha);
}
