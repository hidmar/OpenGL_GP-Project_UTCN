#version 410 core

in vec3 fPosEye;
in vec3 fNormalEye;
in vec3 fTangentEye;
in vec2 fTexCoords;
in vec3 fSplatWeights;
in vec4 fFragPosLightSpace;

out vec4 fColor;

uniform mat4 view;
uniform int uShadingMode;

uniform sampler2D mossColorMap;
uniform sampler2D mossNormalMap;
uniform sampler2D snowColorMap;
uniform sampler2D snowNormalMap;
uniform sampler2D pathColorMap;
uniform sampler2D pathNormalMap;
uniform sampler2D shadowMap;

uniform vec3 uLightDirWorld;
uniform vec3 uLightColor;
uniform vec3 uAmbientColor;

uniform vec3 uPointPos1World;
uniform vec3 uPointColor1;

uniform vec3 uPointPos2World;
uniform vec3 uPointColor2;

uniform bool uFlashlightOn;
uniform vec3 uSpotPosWorld;
uniform vec3 uSpotDirWorld;
uniform vec3 uSpotColor;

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

vec3 computePointLight(vec3 posWorld, vec3 lightColor, vec3 normalEye, vec3 viewDir, vec3 albedo, float specScale, float linAtten, float quadAtten)
{
    vec3 lightPosEye = (view * vec4(posWorld, 1.0)).xyz;
    vec3 toLight = lightPosEye - fPosEye;
    float dist = length(toLight);
    vec3 L = toLight / max(dist, 0.0001);

    float atten = 1.0 / (1.0 + linAtten * dist + quadAtten * dist * dist);
    float diff = max(dot(normalEye, L), 0.0);

    vec3 halfVec = normalize(L + viewDir);
    float spec = pow(max(dot(normalEye, halfVec), 0.0), 24.0) * specScale;

    return (diff * albedo + vec3(spec)) * lightColor * atten;
}

void main()
{
    vec3 w = fSplatWeights;
    float wSum = max(w.x + w.y + w.z, 0.0001);
    w /= wSum;

    vec2 uvMoss = fTexCoords * 1.15;
    vec2 uvSnow = fTexCoords * 0.90;
    vec2 uvPath = fTexCoords * 1.45;

    vec3 mossAlb = texture(mossColorMap, uvMoss).rgb;
    vec3 snowAlb = texture(snowColorMap, uvSnow).rgb;
    vec3 pathAlb = texture(pathColorMap, uvPath).rgb;
    vec3 albedo = mossAlb * w.x + snowAlb * w.y + pathAlb * w.z;

    vec3 baseN = normalize(fNormalEye);
    vec3 N;
    if (uShadingMode == 1) {
        N = normalize(cross(dFdx(fPosEye), dFdy(fPosEye)));
        if (!gl_FrontFacing) N = -N;
    } else {
        N = baseN;
        vec3 tOrtho = fTangentEye - dot(fTangentEye, baseN) * baseN;
        if (dot(tOrtho, tOrtho) > 1e-6) {
            vec3 T = normalize(tOrtho);
            //bitangent along +z
            vec3 B = cross(T, baseN);
            mat3 TBN = mat3(T, B, baseN);

            vec3 nMoss = texture(mossNormalMap, uvMoss).xyz * 2.0 - 1.0;
            vec3 nSnow = texture(snowNormalMap, uvSnow).xyz * 2.0 - 1.0;
            vec3 nPath = texture(pathNormalMap, uvPath).xyz * 2.0 - 1.0;
            vec3 blendedTangentN = normalize(nMoss * w.x + nSnow * w.y + nPath * w.z);
            N = normalize(TBN * blendedTangentN);
        }
    }

    float specScale = 0.08 * w.x + 0.25 * w.y + 0.16 * w.z;
    vec3 viewDir = normalize(-fPosEye);

    //directional light and shadows
    vec3 dirLightEye = normalize((view * vec4(uLightDirWorld, 0.0)).xyz);
    float diffDir = max(dot(N, dirLightEye), 0.0);
    vec3 halfDir = normalize(dirLightEye + viewDir);
    float specDir = pow(max(dot(N, halfDir), 0.0), 24.0) * specScale;
    float shadow = computeShadow(fFragPosLightSpace, baseN, dirLightEye);

    vec3 color = uAmbientColor * albedo + (1.0 - shadow) * (diffDir * albedo + vec3(specDir)) * uLightColor;

    //campfire light
    color += computePointLight(uPointPos1World, uPointColor1, N, viewDir, albedo, specScale, 0.11, 0.045);

    //lantern light
    color += computePointLight(uPointPos2World, uPointColor2, N, viewDir, albedo, specScale, 0.18, 0.10);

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
        float specSpot = pow(max(dot(N, halfSpot), 0.0), 24.0) * specScale;

        color += intensity * atten * (diffSpot * albedo + vec3(specSpot)) * uSpotColor;
    }

    if (uEnableFog) {
        float dist = length(fPosEye);
        float fogFactor = clamp(exp(-pow(dist * uFogDensity, 2.0)), 0.0, 1.0);
        color = mix(uFogColor, color, fogFactor);
    }

    color = color / (vec3(1.0) + color * 0.42);
    color = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));

    fColor = vec4(color, 1.0);
}
