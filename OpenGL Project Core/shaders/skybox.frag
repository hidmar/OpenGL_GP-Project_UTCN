#version 410 core

in vec3 fTexCoords;
out vec4 fColor;

uniform samplerCube duskSkybox;
uniform samplerCube nightSkybox;
uniform float uNightFactor;

uniform bool uEnableFog;
uniform vec3 uFogColor;

void main()
{
    vec3 dir = normalize(fTexCoords);
    vec3 duskCol = texture(duskSkybox, dir).rgb;
    vec3 nightCol = texture(nightSkybox, dir).rgb;

    //dusk tint
    float duskCloudLum = dot(duskCol, vec3(0.299, 0.587, 0.114));
    vec3 duskGrade = mix(vec3(0.76, 0.56, 0.58), vec3(0.48, 0.52, 0.72), smoothstep(0.08, 0.55, dir.y));
    vec3 styledDusk = mix(duskCol, vec3(duskCloudLum) * duskGrade * 1.45, 0.65);

    //blend dusk and night
    vec3 skyCol = mix(styledDusk, nightCol * 0.75, clamp(uNightFactor, 0.0, 1.0));

    //blend horizon into fog
    float horizonBlend = 1.0 - smoothstep(-0.02, 0.27, dir.y);
    vec3 horizonColor = uEnableFog ? uFogColor : mix(vec3(0.32, 0.22, 0.26), vec3(0.03, 0.04, 0.08), clamp(uNightFactor, 0.0, 1.0));
    skyCol = mix(skyCol, horizonColor, horizonBlend * (uEnableFog ? 0.94 : 0.75));

    skyCol = skyCol / (vec3(1.0) + skyCol * 0.42);
    skyCol = pow(max(skyCol, vec3(0.0)), vec3(1.0 / 2.2));
    fColor = vec4(skyCol, 1.0);
}
