#version 410 core

layout(location = 0) in vec3 vPosition;

uniform mat4 model;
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

    gl_Position = lightSpaceTrMatrix * model * vec4(localPos, 1.0);
}
