// Fonctions partagees : bruit, ciel, brouillard, faisceau du phare
uniform float time;
uniform vec3 viewPos;
uniform float flash;          // eclair (0..1)

uniform vec3 moonDir;         // direction vers la lune
uniform vec3 lampPos;
uniform vec3 beamDir;
uniform float lampOn;
uniform mat4 lampSpace;       // projection * vue depuis la lampe
uniform sampler2DShadow shadowMap;

uniform vec3 boatLightPos;
uniform vec3 boatLightColor;

const vec3 MOON_COLOR = vec3(0.42, 0.52, 0.75);
const vec3 LAMP_COLOR = vec3(1.0, 0.85, 0.55);

float hash(vec2 p)
{
    vec3 q = fract(vec3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

float noise(vec2 p)
{
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x),
               mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

float fbm(vec2 p)
{
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 4; ++i)
    {
        v += a * noise(p);
        p = mat2(1.6, 1.2, -1.2, 1.6) * p;
        a *= 0.5;
    }
    return v;
}

// Ciel de nuit sans les etoiles : sert aussi aux reflets et au brouillard
vec3 skyColor(vec3 d)
{
    float h = max(d.y, 0.0);
    vec3 c = mix(vec3(0.030, 0.045, 0.070), vec3(0.004, 0.007, 0.018), pow(h, 0.45));
    float m = max(dot(d, moonDir), 0.0);
    c += MOON_COLOR * (0.10 * pow(m, 8.0) + 0.25 * pow(m, 90.0));
    return c + flash * vec3(0.10, 0.12, 0.18) * (1.0 - 0.6 * h);
}

vec3 applyFog(vec3 c, vec3 pos)
{
    vec3 v = pos - viewPos;
    float d = length(v) * 0.0085;
    vec3 dir = normalize(vec3(v.x, 0.02 * length(v), v.z));
    return mix(skyColor(dir), c, exp(-d * d));
}

// Part de lumiere du phare recue en un point : cone, distance et ombre (PCF)
float beamLight(vec3 pos, float bias)
{
    vec3 v = pos - lampPos;
    float d = length(v);
    float cone = smoothstep(cos(radians(10.0)), cos(radians(7.0)), dot(v / d, beamDir));
    if (cone * lampOn <= 0.0)
        return 0.0;

    vec4 p = lampSpace * vec4(pos, 1.0);
    vec3 s = p.xyz / p.w * 0.5 + 0.5;
    float lit = 0.0;
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            lit += texture(shadowMap, vec3(s.xy + vec2(x, y) * texel, s.z - bias));
    return lampOn * cone * lit / 9.0 * 7.0 / (1.0 + d * d / 900.0);
}
