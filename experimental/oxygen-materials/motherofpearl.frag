#version 440
// Rebuild with qsb --qt6 -o motherofpearl.frag.qsb motherofpearl.frag

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 panelSize;
    vec2 tilt;
    vec2 lightPosition;
    float lightRadius;
    float lightIntensity;
    float textureScale;
    float shimmerPhase;
    float sparkleDensity;
    float sparkleStrength;
    float motionSparkle;
};

float hash(vec2 p)
{
    vec3 q = fract(p.xyx * vec3(0.1031, 0.1030, 0.0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

float noise2(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 w = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1,0)), w.x),
               mix(hash(i + vec2(0,1)), hash(i + vec2(1,1)), w.x), w.y);
}

// A broad reflection along the grain and a much narrower one across it.
float sheen(vec2 v, vec2 tangent, vec2 roughness)
{
    vec2 q = vec2(dot(v, tangent), dot(v, vec2(-tangent.y, tangent.x))) / roughness;
    return exp(-dot(q,q));
}

void main()
{
    vec2 pixel = qt_TexCoord0 * panelSize;
    vec2 p = pixel / (245.0 * max(textureScale, 0.01)) + vec2(2.84, 5.38);
    mat2 rotate = mat2(0.8, 0.6, -0.6, 0.8);
    vec2 warp = vec2(noise2(p * 1.15), noise2(p * 1.4 + 8.3)) - 0.5;
    vec2 q = rotate * (p + 0.45 * warp);
    float strata = q.y + 0.24 * noise2(q * 2.25) + 0.065 * noise2(rotate * q * 5.3);
    float ripple = noise2(vec2(q.x * 8.0, strata * 52.0));
    float layer = strata + (0.024 * ripple + 0.007 * noise2(q * 36.0));
    float grain = noise2(vec2(q.x * 21.0, layer * 180.0));
    float scales = mix(noise2(vec2(q.x * 5.0, layer * 22.0)), noise2(vec2(q.x * 19.0, layer * 41.0)), 0.23);
    float terraces = smoothstep(0.32, 0.68, scales);
    float ridge = exp(-abs(scales - 0.5) * 55.0);

    // Tilt changes the optical path through overlapping layers of nacre.
    vec2 view = (qt_TexCoord0 - 0.5) * vec2(0.78, 0.64) + tilt;
    float film = noise2(vec2(q.x * 1.75, layer * 3.4));
    float phase = 8.0 * film + 1.40 * terraces + 3.8 * strata + 6.2 * dot(view, warp + vec2(0.46, 0.7));

    float angle = -0.63 + 1.45 * warp.x + 0.42 * (film - 0.5);
    vec2 tangent = vec2(cos(angle), sin(angle));
    vec2 normal = warp * 0.42 + (terraces - 0.5) * vec2(0.07, 0.10) + (grain - 0.5) * vec2(0.025, 0.04);

    // Vary the interference with the light's angle across the grain.
    vec2 offset = (pixel - lightPosition) / max(lightRadius, 1.0);
    vec2 across = vec2(-tangent.y, tangent.x);
    float incidence = dot(offset + normal, across);
    float drift = sin(shimmerPhase + 5.0 * film + 2.0 * strata);
    float falloff = exp(-1.65 * dot(offset, offset));
    phase += lightIntensity * falloff * (4.8 * incidence + 0.72 * drift);
    vec3 iridescence = cos(phase + vec3(0.0, 2.15, 4.25));
    vec3 silk = cos(phase * 0.61 + 5.0 * warp.y + vec3(1.0, 4.5, 2.8));
    vec2 reflected = view + normal;
    float broad = sheen(reflected + vec2(-0.09, 0.13), tangent, vec2(0.74, 0.24));
    float glint = sheen(reflected + vec2(-0.09, 0.13), tangent, vec2(0.52, 0.043));
    float bounce = sheen(reflected + vec2(0.28, 0.46), tangent, vec2(0.62, 0.16));

    // Use the full texture range before the window applies its low overlay opacity.
    vec3 color = vec3(0.046, 0.034, 0.024);
    color += (film - 0.5) * 0.095 + (grain - 0.5) * 0.045 + (terraces - 0.5) * 0.045;
    vec3 nacre = (iridescence * 0.033 + silk * 0.024) * (0.50 + 0.85 * film);
    color += nacre;
    color += ridge * (0.021 + 0.016 * broad);
    color += vec3(0.102, 0.108, 0.117) * broad + 0.078 * glint;
    color += vec3(0.092, 0.076, 0.064) * bounce;
    fragColor = vec4(clamp(color * 4.8, 0.0, 1.0), 1.0) * qt_Opacity;

    // Broad, diffuse light with a soft reflection along the grain.
    float highlight = sheen(offset + 0.85 * normal + across * (0.12 * drift), tangent, vec2(0.95, 0.54));
    float power = falloff * (0.72 + 0.28 * highlight + 0.04 * ridge);
    float alpha = lightIntensity * (1.0 - exp(-10.0 * qt_Opacity * power));

    // Amplify the existing interference colors most along the green-purple axis.
    float greenPurple = nacre.g - 0.5 * (nacre.r + nacre.b);
    vec3 chroma = nacre - dot(nacre, vec3(0.25, 0.50, 0.25));
    float gain = 0.9 + 3.2 * smoothstep(0.01, 0.075, abs(greenPurple));
    vec3 pearlLight = vec3(0.96, 0.955, 0.975) + gain * chroma;
    fragColor = mix(fragColor, vec4(clamp(pearlLight, 0.0, 1.0), 1.0), alpha);

    // Keep dithering at one colour step regardless of the panel's speed.
    vec2 texel = floor(gl_FragCoord.xy);
    float dither = (hash(texel) - 0.5) / 255.0;
    fragColor.rgb = clamp(fragColor.rgb + dither, vec3(0.0), vec3(fragColor.a));

    // One candidate pixel per cell keeps neighboring flashes from merging.
    const float cellSize = 18.0;
    vec2 grainDirection = tangent * sign(vec2(dFdx(pixel.x), dFdy(pixel.y)));
    vec2 firstCell = floor(texel / cellSize - 0.5);
    float proximity = 2.0 * lightIntensity * exp(-4.5 * dot(offset, offset));
    // Motion reveals more glints and deepens their colour without speeding up the flip.
    float chance = sparkleDensity * (4.0 + 25.75 * proximity + 10.0 * motionSparkle);
    float coreStrength = 0.65 + 0.30 * motionSparkle;
    float textureAmount = min(1.0, qt_Opacity / 0.06);
    float strength = sparkleStrength * (0.55 + 0.45 * proximity) * textureAmount;
    const vec3 lime = vec3(0.76, 1.0, 0.34);
    const vec3 purple = vec3(0.72, 0.43, 1.0);
    for (int i = 0; i < 4; ++i) {
        // GLSL 1.20 and GLSL ES 1.00 lack integer modulo.
        float fi = float(i);
        vec2 cell = firstCell + vec2(mod(fi, 2.0), floor(fi * 0.5));
        float tick = shimmerPhase / 6.2831853 + hash(cell);
        vec2 key = cell + vec2(17.7, 31.3) * mod(floor(tick), 12.0);
        float roll = hash(key + 47.2);
        if (roll >= chance)
            continue;

        vec2 center = cell * cellSize + floor(cellSize * vec2(hash(key), hash(key + 73.1)));
        vec2 d = texel - center;
        float r2 = dot(d, d);
        if (r2 > 49.0)
            continue;

        float t = fract(tick);
        float weight = 1.0 - smoothstep(0.7 * chance, chance, roll);
        float pulse = 1.0 - smoothstep(0.0, 0.5, abs(t - 0.5));
        bool toPurple = hash(key + 19.7) < 0.5;
        vec3 targetHue = toPurple ? purple : lime;
        vec3 hue = mix(toPurple ? lime : purple, targetHue, smoothstep(0.38, 0.62, t));

        // Let the color catch the light briefly along the local grain.
        float glimmer = 1.0 - smoothstep(0.0, 0.14, abs(t - 0.5));
        float fleck = sheen(d, grainDirection, vec2(1.7 + 1.5 * hash(key + 3.0), 0.95));
        float core = 1.0 - step(0.5, r2);
        float glow = min(1.0, strength * weight);
        // A different peak per glint, stable for the whole color flip.
        float peak = mix(0.45, 1.0, hash(key + 51.8));
        vec3 highlightColor = mix(vec3(1.0), targetHue, 0.40 - 0.34 * core);
        fragColor = mix(fragColor, vec4(hue, 1.0), coreStrength * glow * core * pulse);
        fragColor = mix(fragColor, vec4(highlightColor, 1.0), peak * glow * glimmer * fleck);
    }
}
