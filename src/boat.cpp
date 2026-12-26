#include "boat.hpp"
#include "waves.hpp"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

using namespace glm;

static const float SPEED = 3.6f;
static const vec2 START(-62.0f, 22.0f);
static const float END_X = 62.0f;
static const float BOW = 3.6f;           // distance centre -> proue
static const float SINK_DURATION = 11.0f;

bool beamTouches(vec3 lamp, vec3 beamDir, vec3 point)
{
    vec3 v = point - lamp;
    float d = length(v);
    return d < BEAM_RANGE && dot(v / d, beamDir) > std::cos(radians(BEAM_ANGLE));
}

void Boat::reset()
{
    state = Sailing;
    pos = START;
    dir = vec2(1, 0);
    sinkTime = 0;
    segment = 0;
    t = 0;
}

// Construit la trajectoire de contournement : une courbe vers le large,
// puis une courbe qui revient sur la route initiale (tangentes continues)
void Boat::startAvoiding()
{
    state = Avoiding;
    segment = 0;
    t = 0;
    vec2 side = REEF_CENTER + vec2(0.0f, 11.5f);
    float d = max(side.x - pos.x, 6.0f) * 0.45f;
    curve[0][0] = pos;
    curve[0][1] = pos + dir * d;
    curve[0][2] = side - vec2(d, 0);
    curve[0][3] = side;

    curve[1][0] = side;
    curve[1][1] = side + vec2(16, 0);
    curve[1][2] = vec2(END_X - 20, START.y);
    curve[1][3] = vec2(END_X, START.y);
}

void Boat::update(float dt, bool lit)
{
    if (state == Sinking)
    {
        sinkTime += dt;
        if (sinkTime > SINK_DURATION)
            reset();
        return;
    }

    if (state == Sailing)
    {
        if (lit && pos.x < REEF_CENTER.x)
            startAvoiding();
        else
            pos += dir * SPEED * dt;
    }

    if (state == Avoiding)
    {
        // Avance a vitesse constante : dt parametrique = distance / |B'(t)|
        const vec2* p = curve[segment];
        float u = 1 - t;
        vec2 tangent = 3 * u * u * (p[1] - p[0]) + 6 * u * t * (p[2] - p[1]) + 3 * t * t * (p[3] - p[2]);
        t = std::min(t + SPEED * dt / length(tangent), 1.0f);
        u = 1 - t;
        pos = u * u * u * p[0] + 3 * u * u * t * p[1] + 3 * u * t * t * p[2] + t * t * t * p[3];
        dir = normalize(tangent);
        if (t >= 1.0f && segment == 0)
        {
            segment = 1;
            t = 0;
        }
    }

    if (distance(pos + dir * BOW, REEF_CENTER) < REEF_RADIUS)
    {
        state = Sinking;
        sinkTime = 0;
    }
    else if (pos.x >= END_X - 0.01f)
        reset();
}

mat4 Boat::modelMatrix(float time) const
{
    // Hauteur de l'eau a la proue, a la poupe et sur les cotes -> tangage et roulis
    vec2 right(-dir.y, dir.x);
    float bow = waterHeight(pos + dir * 3.0f, time), stern = waterHeight(pos - dir * 3.0f, time);
    float star = waterHeight(pos + right * 1.3f, time), port = waterHeight(pos - right * 1.3f, time);

    vec3 z = normalize(vec3(dir.x * 6.0f, bow - stern, dir.y * 6.0f));
    vec3 side = normalize(vec3(right.x * 2.6f, (star - port) * 0.6f, right.y * 2.6f));
    vec3 y = normalize(cross(side, z));
    vec3 x = cross(y, z);

    mat4 m(vec4(x, 0), vec4(y, 0), vec4(z, 0),
           vec4(pos.x, (bow + stern + star + port) * 0.25f, pos.y, 1));

    if (state == Sinking)
    {
        // Le bateau se couche, pique du nez puis coule
        float s = sinkTime / SINK_DURATION, e = s * s * (3 - 2 * s);
        m[3].y += 0.5f * std::min(sinkTime * 2.0f, 1.0f) - 9.0f * s * s;
        m = rotate(m, radians(38.0f) * e, vec3(1, 0, 0));
        m = rotate(m, radians(50.0f) * e, vec3(0, 0, 1));
    }
    return m;
}
