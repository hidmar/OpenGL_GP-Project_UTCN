#version 410 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;
layout(location = 3) in vec3 vTangent;
layout(location = 4) in vec3 vSplatWeights;

out vec3 fPosEye;
out vec3 fNormalEye;
out vec3 fTangentEye;
out vec2 fTexCoords;
out vec3 fSplatWeights;
out vec4 fFragPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
uniform mat4 lightSpaceTrMatrix;

void main()
{
    vec4 worldPos = model * vec4(vPosition, 1.0);
    vec4 eyePos = view * worldPos;

    fPosEye = eyePos.xyz;
    fNormalEye = normalize(normalMatrix * vNormal);
    fTangentEye = normalize(normalMatrix * vTangent);
    fTexCoords = vTexCoords;
    fSplatWeights = vSplatWeights;
    fFragPosLightSpace = lightSpaceTrMatrix * worldPos;

    gl_Position = projection * eyePos;
}
