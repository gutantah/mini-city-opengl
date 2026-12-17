#version 410 core

in vec3 fPosition;
in vec3 fNormal;
in vec2 fTexCoords;
in vec4 fragPosLightSpace;

out vec4 fColor;

// matrices
uniform mat4 model;
uniform mat4 view;
uniform mat3 normalMatrix;

// directional lighting
uniform vec3 lightDir;
uniform vec3 lightColor;

// point lights
#define MAX_POINT_LIGHTS 64
struct PointLight {
    vec3 position;
    vec3 color;
    float constant;
    float linear;
    float quadratic;
};
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;

// spot light
struct SpotLight {
    vec3 position;     // in eye space (0, 0, 0)
    vec3 direction;    // in eye space (0, 0, -1)
    vec3 color;
    float cutOff;      // cos(inside angle)
    float outerCutOff; // cos(outside angle)
    float constant;
    float linear;
    float quadratic;
};
uniform SpotLight flashlight;
uniform int flashlightOn;

// textures
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D shadowMap;

// lighting parameters
float ambientStrength = 0.12f;
float specularStrength = 0.5f;
float shininess = 32.0f;

uniform int isFlat;
uniform int noTexture;
uniform int isTrain;
uniform int isBottle;
uniform float alphaOverride; // 1.0 normal obj, <1.0 for glass
uniform vec3 cameraPos;

// fog
uniform int fogEnabled;
uniform vec3 fogColor;

float computeShadow(vec3 normalEye, vec3 lightDirN)
{
    // perspective divide [-1,1]
    vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    // transform to [0,1]
    normalizedCoords = normalizedCoords * 0.5f + 0.5f;

    if (normalizedCoords.z > 1.0f) {
        return 0.0f;
    }

    float currentDepth = normalizedCoords.z;
    float bias = max(0.005f * (1.0f - dot(normalEye, lightDirN)), 0.0008f);

    // PCF 3x3
    float shadow = 0.0f;
    vec2 texelSize = 1.0f / textureSize(shadowMap, 0);
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, normalizedCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (currentDepth - bias > pcfDepth) ? 1.0f : 0.0f;
        }
    }
    shadow /= 9.0f;

    return shadow;
}

vec3 computeDirLight(vec3 normalEye, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
    vec3 lightDirN = normalize(vec3(view * vec4(lightDir, 0.0f)));

    // ambient
    vec3 ambient = ambientStrength * lightColor * diffuseTex;

    // diffuse
    vec3 diffuse = max(dot(normalEye, lightDirN), 0.0f) * lightColor * diffuseTex;

    // speculative Blinn-Phong
    vec3 halfVector = normalize(lightDirN + viewDir);
    float specCoeff = pow(max(dot(normalEye, halfVector), 0.0f), shininess);
    vec3 specular = specularStrength * specCoeff * lightColor * specularTex;

    float shadow = computeShadow(normalEye, lightDirN);

    return ambient + (1.0f - shadow) * (diffuse + specular);
}

vec3 computePointLight(PointLight light, vec3 normalEye, vec3 fPosEye, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
    vec3 lightVec = light.position - fPosEye;
    float dist = length(lightVec);
    vec3 lightDirN = lightVec / max(dist, 0.0001f);

    float att = 1.0f / (light.constant + light.linear * dist + light.quadratic * (dist * dist));

    vec3 ambient = att * 0.12f * light.color * diffuseTex;

    // diffuse
    vec3 diffuse = att * max(dot(normalEye, lightDirN), 0.0f) * light.color * diffuseTex;

    // speculative
    vec3 halfVector = normalize(lightDirN + viewDir);
    float specCoeff = pow(max(dot(normalEye, halfVector), 0.0f), shininess);
    vec3 specular = att * specularStrength * specCoeff * light.color * specularTex;

    return ambient + diffuse + specular;
}

vec3 computeSpotLight(SpotLight light, vec3 normalEye, vec3 fPosEye, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
    vec3 lightVec = light.position - fPosEye;
    float dist = length(lightVec);
    vec3 lightDirN = lightVec / max(dist, 0.0001f);

    float theta = dot(lightDirN, normalize(-light.direction));
    float epsilon = max(light.cutOff - light.outerCutOff, 0.0001f);
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0f, 1.0f);
    if (intensity <= 0.001f) {
        return vec3(0.0f);
    }

    float att = 1.0f / (light.constant + light.linear * dist + light.quadratic * (dist * dist));

    vec3 ambient = att * intensity * 0.05f * light.color * diffuseTex;
    vec3 diffuse = att * intensity * max(dot(normalEye, lightDirN), 0.0f) * light.color * diffuseTex;

    vec3 halfVector = normalize(lightDirN + viewDir);
    float specCoeff = pow(max(dot(normalEye, halfVector), 0.0f), shininess);
    vec3 specular = att * intensity * specularStrength * specCoeff * light.color * specularTex;

    return ambient + diffuse + specular;
}

float computeFog(vec4 fragmentPosEyeSpace)
{
    float fogDensity = 0.11f;
    float fragmentDistance = length(fragmentPosEyeSpace);
    float fogFactor = exp(-pow(fragmentDistance * fogDensity, 2.0f));

    return clamp(fogFactor, 0.0f, 1.0f);
}

void main()
{
    vec3 fPosWorld = vec3(model * vec4(fPosition, 1.0f));

    bool camInMetro =
        (cameraPos.z >= 8.75f && cameraPos.x >= 13.35f && cameraPos.x <= 17.45f && cameraPos.y <= 2.65f) ||
        (cameraPos.z >= 12.50f && cameraPos.x >= 7.00f && cameraPos.x <= 20.50f && cameraPos.y <= -0.35f);

    if (!camInMetro) {
        bool isMetroZone =
            (fPosWorld.z > 9.78f && fPosWorld.y < 2.63f) ||
            (fPosWorld.y < -0.22f && fPosWorld.z > 8.80f);

        if (isMetroZone) {
            if (cameraPos.z >= 8.80f) {
                discard;
            }
            float tPortal = (8.80f - cameraPos.z) / max(fPosWorld.z - cameraPos.z, 0.0001f);
            vec2 portalHit = cameraPos.xy + tPortal * (fPosWorld.xy - cameraPos.xy);
            bool throughPortal = (tPortal >= 0.0f && tPortal <= 1.0f) &&
                                 (portalHit.x >= 13.42f && portalHit.x <= 17.38f) &&
                                 (portalHit.y >= -0.25f && portalHit.y <= 2.62f);
            if (!throughPortal) {
                discard;
            }
        }
    }

    vec4 texColor;
    vec3 specularTex;
    if (isBottle == 1) {
        if (fPosition.y > 0.268f) {
            texColor = vec4(0.08f, 0.30f, 0.78f, 1.0f);
            specularTex = vec3(0.15f);
        } else if (fPosition.y > 0.085f && fPosition.y < 0.165f) {
            float band = smoothstep(0.115f, 0.120f, fPosition.y) * (1.0f - smoothstep(0.138f, 0.143f, fPosition.y));
            vec3 labelCol = mix(vec3(0.90f, 0.92f, 0.94f), vec3(0.15f, 0.50f, 0.85f), band);
            texColor = vec4(labelCol, 1.0f);
            specularTex = vec3(0.10f);
        } else {
            texColor = vec4(0.55f, 0.78f, 0.92f, 1.0f);
            specularTex = vec3(0.15f);
        }
    } else {
        texColor = texture(diffuseTexture, fTexCoords);
        if (texColor.a < 0.1f) {
            discard;
        }
        specularTex = texture(specularTexture, fTexCoords).rgb;
    }

    vec3 diffuseTex = texColor.rgb;
    if (noTexture == 1) {
        diffuseTex = vec3(0.72f);
        specularTex = vec3(0.30f);
    }

    vec4 fPosEye = view * model * vec4(fPosition, 1.0f);
    vec3 normalEye;
    if (isFlat == 1) {
        normalEye = normalize(cross(dFdx(fPosEye.xyz), dFdy(fPosEye.xyz))); // low-poly
    } else {
        normalEye = normalize(normalMatrix * fNormal); // smooth
    }

    vec3 viewDir = normalize(-fPosEye.xyz);

    float surfaceFactor = smoothstep(-1.2f, 0.0f, fPosWorld.y);
    vec3 totalColor = computeDirLight(normalEye, viewDir, diffuseTex, specularTex) * surfaceFactor;

    int count = min(numPointLights, MAX_POINT_LIGHTS);
    for (int i = 0; i < count; i++) {
        totalColor += computePointLight(pointLights[i], normalEye, fPosEye.xyz, viewDir, diffuseTex, specularTex);
    }

    if (flashlightOn == 1) {
        totalColor += computeSpotLight(flashlight, normalEye, fPosEye.xyz, viewDir, diffuseTex, specularTex);
    }

    if (fPosWorld.y < -0.4f && fPosWorld.x < 12.05f) {
        if (isTrain == 1 && (fPosWorld.z < 25.4f || fPosWorld.z > 135.6f)) {
            discard;
        }
        float northFade = smoothstep(27.5f, 36.5f, fPosWorld.z);
        float southFade = 1.0f - smoothstep(130.0f, 134.8f, fPosWorld.z);
        totalColor *= (northFade * southFade);
    }

    vec3 finalColor = min(totalColor, 1.0f);

    if (fogEnabled == 1) {
        float heightMask = smoothstep(-1.1f, -0.25f, fPosWorld.y);
        float entranceMask = 1.0f - smoothstep(8.8f, 11.8f, fPosWorld.z);
        float surfaceFogMask = heightMask * entranceMask;

        if (cameraPos.z >= 11.8f || cameraPos.y < -0.5f) {
            surfaceFogMask = 0.0f;
        }

        if (surfaceFogMask > 0.001f) {
            float fogFactor = mix(1.0f, computeFog(fPosEye), surfaceFogMask);
            finalColor = mix(fogColor, finalColor, fogFactor);
        }
    }

    fColor = vec4(finalColor, texColor.a * alphaOverride);
}
