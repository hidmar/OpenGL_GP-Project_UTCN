#version 410 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;
layout(location = 3) in vec4 vTangent;

out vec3 fPosEye;
out vec3 fNormalEye;
out vec3 fTangentEye;
out float fTangentHandedness;
out vec2 fTexCoords;
out vec4 fFragPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
uniform mat4 lightSpaceTrMatrix;

uniform bool uEnableWind;
uniform float uTime;
uniform float uWindStrength;

void main()
{
    vec3 localPos = vPosition;
    if (uEnableWind) {
        vec3 worldBase = vec3(model[3]);
        float heightFactor = clamp(localPos.y * 0.65, 0.0, 2.5);
        localPos.x += sin(uTime * 1.9 + worldBase.x * 0.6 + worldBase.z * 0.5 + localPos.y * 1.4) * uWindStrength * heightFactor * 0.06;
        localPos.z += cos(uTime * 1.5 + worldBase.z * 0.7 + localPos.y * 1.1) * uWindStrength * heightFactor * 0.04;
    }

    vec4 worldPos = model * vec4(localPos, 1.0);
    vec4 eyePos = view * worldPos;

    fPosEye = eyePos.xyz;
    fNormalEye = normalize(normalMatrix * vNormal);
    fTangentEye = normalize(normalMatrix * vTangent.xyz);
    fTangentHandedness = vTangent.w;
    fTexCoords = vTexCoords;
    fFragPosLightSpace = lightSpaceTrMatrix * worldPos;

    gl_Position = projection * eyePos;
}
