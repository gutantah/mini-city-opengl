#version 410 core

in vec3 textureCoordinates;
out vec4 color;

uniform samplerCube skybox;
uniform float dayFactor; // 0.0 = night, 1.0 = day
uniform int fogEnabled;
uniform vec3 fogColor;

float hash(vec3 p)
{
    p = fract(p * vec3(443.8975, 397.2973, 491.1871));
    p += dot(p, p.yxz + 19.19);
    return fract((p.x + p.y) * p.z);
}

float computeStars(vec3 dir)
{
    float horizonMask = smoothstep(0.05, 0.28, dir.y);
    if (horizonMask <= 0.001) {
        return 0.0;
    }

    vec3 grid = dir * 240.0;
    vec3 cell = floor(grid);
    vec3 f = fract(grid) - 0.5;

    float rnd = hash(cell);
    if (rnd > 0.996) {
        float dist = length(f);
        float intensity = smoothstep(0.28, 0.0, dist);
        float brightness = mix(0.35, 1.0, fract(rnd * 137.5));
        return intensity * brightness * horizonMask;
    }
    return 0.0;
}

void main()
{
    vec3 dir = normalize(textureCoordinates);

    vec3 daySky = texture(skybox, textureCoordinates).rgb;

    vec3 nightBase = vec3(0.003, 0.006, 0.018);
    vec3 nightSky = nightBase + daySky * vec3(0.018, 0.028, 0.062);

    float horizonGlow = exp(-abs(dir.y) * 6.5);
    nightSky += vec3(0.012, 0.016, 0.032) * horizonGlow;

    float cloudMask = smoothstep(0.38, 0.72, daySky.r / max(daySky.b, 0.001));
    float clearSkyMask = 1.0 - cloudMask;
    float stars = computeStars(dir) * clearSkyMask * (1.0 - smoothstep(0.0, 0.45, dayFactor));
    nightSky += vec3(0.85, 0.90, 1.0) * stars * 0.75;

    float t = smoothstep(0.0, 1.0, dayFactor);
    vec3 skyColor = mix(nightSky, daySky, t);

    float twilight = sin(t * 3.14159265);
    float twilightBand = exp(-max(dir.y, 0.0) * 5.0) * smoothstep(-0.25, 0.05, dir.y);
    vec3 duskColor = vec3(0.55, 0.22, 0.08);
    skyColor = mix(skyColor, skyColor + duskColor * 0.45, twilight * twilightBand);

    if (fogEnabled == 1) {
        float horizonFog = exp(-abs(dir.y) * 2.5);
        skyColor = mix(skyColor, fogColor, horizonFog * 0.95);
    }

    color = vec4(skyColor, 1.0);
}
