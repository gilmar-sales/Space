#version 450
#extension GL_GOOGLE_include_directive : require

#include "Include/freya_limits.inc"
// Keep Freya's lighting, descriptor layout and debug views for scene geometry.
#define main freyaLighting
#include "Include/lighting_deferred.inc"
#undef main

vec3 skyHash(vec3 cell)
{
    vec3 p = fract(cell * vec3(.1031, .1030, .0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.xxy + p.yxx) * p.zyx);
}

float dustNoise(vec3 p)
{
    vec3 base = floor(p);
    vec3 t = smoothstep(vec3(0), vec3(1), fract(p));
    vec2 slabs;
    for (int i = 0; i < 2; ++i)
    {
        vec3 b = base + vec3(0, 0, i);
        slabs[i] = mix(mix(skyHash(b).x, skyHash(b + vec3(1,0,0)).x, t.x),
                       mix(skyHash(b + vec3(0,1,0)).x, skyHash(b + vec3(1,1,0)).x, t.x), t.y);
    }
    return mix(slabs.x, slabs.y, t.z);
}

// Evaluate small, isolated points on the unit sphere. No UV seam or polar stretching.
vec3 starLayer(vec3 ray, float frequency, float radius, float brightness)
{
    vec3 p = ray * frequency;
    vec3 seed = skyHash(floor(p));
    vec3 offset = fract(p) - (.15 + .7 * seed);
    float r2 = dot(offset, offset) / (radius * radius);
    float core = exp2(-r2);
    float glow = .055 * exp2(-r2 * .09);
    vec3 tint = mix(vec3(.45, .7, 1), vec3(1, .78, .55), seed.y * seed.y);
    return tint * brightness * (.2 + .8 * seed.x) * (core + glow);
}

vec3 universe(vec3 ray)
{
    vec3 p = ray * 5. + vec3(13, 7, 29);
    float cloud = .55 * dustNoise(p) + .26 * dustNoise(p * 2.3)
                + .13 * dustNoise(p * 5.1) + .06 * dustNoise(p * 12.);
    float latitude = dot(ray, normalize(vec3(.42, 1., .13))) + .38 * (cloud - .5);
    float band = exp2(-38. * latitude * latitude);
    vec3 haze = mix(vec3(.012, .037, .083), vec3(.072, .017, .084),
                    smoothstep(-.55, .55, ray.x));
    vec3 sky = vec3(.001, .0018, .005) + haze * band * cloud * cloud;
    sky += starLayer(ray, 390., .032, .42) * (.38 + band);
    sky += starLayer(ray, 166., .025, 1.15);
    sky += starLayer(ray, 59., .017, 4.);
    return sky;
}

void main()
{
    float depth = texture(inDepth, inUV).r;
    bool sky = push.reverseZ != 0u ? depth <= 1e-6 : depth >= .999999;
    if (!sky || push.debugMode != 0u)
    {
        freyaLighting();
        return;
    }

    // Ignore camera translation so the sky always stays at infinity.
    vec2 focal = vec2(camera.projection[0][0], camera.projection[1][1]);
    vec3 viewRay = vec3((inUV * 2. - 1.) / focal, -1.);
    outColor = vec4(universe(normalize(transpose(mat3(camera.view)) * viewRay)), 0.);
}
