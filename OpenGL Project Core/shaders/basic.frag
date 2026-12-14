#version 410 core

in vec3 fPosEye;
in vec3 fNormalEye;
in vec3 fTangentEye;
in float fTangentHandedness;
in vec2 fTexCoords;
in vec4 fFragPosLightSpace;

out vec4 fColor;

uniform mat4 view;

//shading mode: smooth or polygonal
uniform int uShadingMode;

//material and textures
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D normalTexture;
uniform bool hasDiffuseTex;
uniform bool hasSpecularTex;
uniform bool hasNormalTex;

uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;
uniform float materialShininess;
uniform float materialAlpha;
uniform vec3 uEmissive;

//directional light
uniform vec3 uLightDirWorld;
uniform vec3 uLightColor;
uniform vec3 uAmbientColor;
uniform sampler2D shadowMap;

//campfire light
uniform vec3 uPointPos1World;
uniform vec3 uPointColor1;

//lantern light
uniform vec3 uPointPos2World;
uniform vec3 uPointColor2;

//flashlight
uniform bool uFlashlightOn;
uniform vec3 uSpotPosWorld;
uniform vec3 uSpotDirWorld;
uniform vec3 uSpotColor;

//fog
uniform bool uEnableFog;
uniform vec3 uFogColor;
uniform float uFogDensity;

float computeShadow(vec4 fragPosLightSpace, vec3 normalEye, vec3 lightDirEye)
{
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.z > 1.0 || projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0) {
        return 0.0;
    }

    float bias = max(0.0032 * (1.0 - max(dot(normalEye, lightDirEye), 0.0)), 0.0009);
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));

    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (projCoords.z - bias > pcfDepth) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

vec3 computePointLight(vec3 posWorld, vec3 lightColor, vec3 normalEye, vec3 viewDir, vec3 albedo, vec3 specCol, float shininess, float linAtten, float quadAtten)
{
    vec3 lightPosEye = (view * vec4(posWorld, 1.0)).xyz;
    vec3 toLight = lightPosEye - fPosEye;
    float dist = length(toLight);
    vec3 L = toLight / max(dist, 0.0001);

    float atten = 1.0 / (1.0 + linAtten * dist + quadAtten * dist * dist);
    float diff = max(dot(normalEye, L), 0.0);

    vec3 halfVec = normalize(L + viewDir);
    float spec = pow(max(dot(normalEye, halfVec), 0.0), shininess);

    return (diff * albedo + spec * specCol) * lightColor * atten;
}

void main()
{
    vec4 texDiff = hasDiffuseTex ? texture(diffuseTexture, fTexCoords) : vec4(pow(max(materialDiffuse, vec3(0.0)), vec3(2.2)), 1.0);
    float alpha = materialAlpha;

    //blend decal over wood
    vec3 albedo = hasDiffuseTex ? mix(vec3(0.24, 0.14, 0.07), texDiff.rgb, texDiff.a) : texDiff.rgb;
    vec3 specCol = hasSpecularTex ? texture(specularTexture, fTexCoords).rgb : max(materialSpecular, vec3(0.08));
    float shininess = max(materialShininess, 16.0);

    vec3 geomN = normalize(fNormalEye);
    vec3 N;
    if (uShadingMode == 1) {
        N = normalize(cross(dFdx(fPosEye), dFdy(fPosEye)));
        if (!gl_FrontFacing) N = -N;
    } else {
        N = geomN;
        if (hasNormalTex) {
            vec3 tOrtho = fTangentEye - dot(fTangentEye, N) * N;
            if (dot(tOrtho, tOrtho) > 1e-6) {
                vec3 T = normalize(tOrtho);
                vec3 B = cross(N, T) * fTangentHandedness;
                mat3 TBN = mat3(T, B, N);
                vec3 nSample = texture(normalTexture, fTexCoords).xyz * 2.0 - 1.0;
                N = normalize(TBN * nSample);
            }
        }
    }

    vec3 viewDir = normalize(-fPosEye);

    //directional light and shadows
    vec3 dirLightEye = normalize((view * vec4(uLightDirWorld, 0.0)).xyz);
    float diffDir = max(dot(N, dirLightEye), 0.0);
    vec3 halfDir = normalize(dirLightEye + viewDir);
    float specDir = pow(max(dot(N, halfDir), 0.0), shininess);

    float shadow = computeShadow(fFragPosLightSpace, geomN, dirLightEye);
    vec3 color = uAmbientColor * albedo + (1.0 - shadow) * (diffDir * albedo + specDir * specCol * 0.45) * uLightColor;

    //campfire light
    color += computePointLight(uPointPos1World, uPointColor1, N, viewDir, albedo, specCol, shininess, 0.11, 0.045);

    //lantern light
    color += computePointLight(uPointPos2World, uPointColor2, N, viewDir, albedo, specCol, shininess, 0.18, 0.10);

    //flashlight
    if (uFlashlightOn) {
        vec3 spotPosEye = (view * vec4(uSpotPosWorld, 1.0)).xyz;
        vec3 spotDirEye = normalize((view * vec4(uSpotDirWorld, 0.0)).xyz);
        vec3 toLight = spotPosEye - fPosEye;
        float dist = length(toLight);
        vec3 L = toLight / max(dist, 0.0001);

        float theta = dot(L, -spotDirEye);
        float innerCut = cos(radians(12.5));
        float outerCut = cos(radians(20.5));
        float intensity = clamp((theta - outerCut) / (innerCut - outerCut), 0.0, 1.0);

        float atten = 1.0 / (1.0 + 0.035 * dist + 0.006 * dist * dist);
        float diffSpot = max(dot(N, L), 0.0);
        vec3 halfSpot = normalize(L + viewDir);
        float specSpot = pow(max(dot(N, halfSpot), 0.0), shininess);

        color += intensity * atten * (diffSpot * albedo + specSpot * specCol) * uSpotColor;
    }

    color += uEmissive;

    //distance fog
    if (uEnableFog) {
        float dist = length(fPosEye);
        float fogFactor = clamp(exp(-pow(dist * uFogDensity, 2.0)), 0.0, 1.0);
        color = mix(uFogColor, color, fogFactor);
    }

    //tonemap and gamma
    color = color / (vec3(1.0) + color * 0.42);
    color = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));

    fColor = vec4(color, alpha);
}
