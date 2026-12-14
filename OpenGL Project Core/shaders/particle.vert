#version 410 core

layout(location = 0) in vec2 vQuadPos;
layout(location = 1) in vec2 vQuadUV;
layout(location = 2) in vec3 iWorldPos;
layout(location = 3) in float iSize;
layout(location = 4) in vec4 iColor;
layout(location = 5) in float iSoftness;

out vec2 fUV;
out vec4 fParticleColor;
out float fSoftness;

uniform mat4 view;
uniform mat4 projection;

void main()
{
    //billboard camera axes
    vec3 camRight = vec3(view[0][0], view[1][0], view[2][0]);
    vec3 camUp    = vec3(view[0][1], view[1][1], view[2][1]);

    vec3 worldPos = iWorldPos + (camRight * vQuadPos.x + camUp * vQuadPos.y) * iSize;
    gl_Position = projection * view * vec4(worldPos, 1.0);

    fUV = vQuadUV;
    fParticleColor = iColor;
    fSoftness = iSoftness;
}
