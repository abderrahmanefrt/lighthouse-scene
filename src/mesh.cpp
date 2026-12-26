#include "mesh.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <glm/gtc/constants.hpp>

using namespace glm;

struct Vertex { vec3 pos, normal; };
typedef std::vector<Vertex> Vertices;

void Mesh::draw() const
{
    glBindVertexArray(vao);
    if (indexed)
        glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, 0);
    else
        glDrawArrays(GL_TRIANGLES, 0, count);
}

static Mesh upload(const Vertices& v, const std::vector<GLuint>& indices = {})
{
    Mesh m;
    GLuint buffers[2];
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(2, buffers);
    glBindBuffer(GL_ARRAY_BUFFER, buffers[0]);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Vertex), v.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, pos));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    m.count = (GLsizei)v.size();
    if (!indices.empty())
    {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
        m.count = (GLsizei)indices.size();
        m.indexed = true;
    }
    glBindVertexArray(0);
    return m;
}

// Triangle a facette plate, normale orientee vers l'exterieur (a l'oppose de 'inside')
static void triangle(Vertices& out, vec3 a, vec3 b, vec3 c, vec3 inside)
{
    vec3 n = cross(b - a, c - a);
    if (length(n) < 1e-7f)
        return;
    n = normalize(n);
    if (dot(n, (a + b + c) / 3.0f - inside) < 0)
        n = -n;
    out.push_back({ a, n });
    out.push_back({ b, n });
    out.push_back({ c, n });
}

static void quad(Vertices& out, vec3 a, vec3 b, vec3 c, vec3 d, vec3 inside)
{
    triangle(out, a, b, c, inside);
    triangle(out, a, c, d, inside);
}

Mesh createLathe(const std::vector<vec2>& profile, int sides)
{
    Vertices v;
    for (size_t i = 0; i + 1 < profile.size(); ++i)
    {
        vec2 p = profile[i], q = profile[i + 1];
        vec2 n = normalize(vec2(q.y - p.y, p.x - q.x));
        for (int s = 0; s < sides; ++s)
        {
            float a0 = two_pi<float>() * s / sides, a1 = two_pi<float>() * (s + 1) / sides;
            auto at = [&](vec2 r, float a) {
                return Vertex{ vec3(r.x * cos(a), r.y, r.x * sin(a)), vec3(n.x * cos(a), n.y, n.x * sin(a)) };
            };
            Vertex A = at(p, a0), B = at(p, a1), C = at(q, a1), D = at(q, a0);
            v.insert(v.end(), { A, B, C, A, C, D });
        }
    }
    return upload(v);
}

Mesh createBox(vec3 s)
{
    vec3 h(s.x / 2, s.y, s.z / 2), in(0, s.y / 2, 0);
    vec3 p[8];
    for (int i = 0; i < 8; ++i)
        p[i] = vec3(i & 1 ? h.x : -h.x, i & 2 ? h.y : 0, i & 4 ? h.z : -h.z);
    Vertices v;
    quad(v, p[0], p[1], p[3], p[2], in);
    quad(v, p[4], p[5], p[7], p[6], in);
    quad(v, p[0], p[1], p[5], p[4], in);
    quad(v, p[2], p[3], p[7], p[6], in);
    quad(v, p[0], p[2], p[6], p[4], in);
    quad(v, p[1], p[3], p[7], p[5], in);
    return upload(v);
}

Mesh createRoof(vec3 s)
{
    float x = s.x / 2, z = s.z / 2;
    vec3 a(-x, 0, -z), b(x, 0, -z), c(x, 0, z), d(-x, 0, z), e(0, s.y, -z), f(0, s.y, z), in(0, s.y * 0.3f, 0);
    Vertices v;
    quad(v, a, d, f, e, in);
    quad(v, b, c, f, e, in);
    quad(v, a, b, c, d, in);
    triangle(v, a, b, e, in);
    triangle(v, d, c, f, in);
    return upload(v);
}

Mesh createRock(float radius, float height, int seed)
{
    const int rings = 14, sides = 26;
    auto point = [&](int r, int s) {
        float a = two_pi<float>() * (s % sides) / sides, b = pi<float>() * r / rings;
        vec3 d(sin(b) * cos(a), cos(b), sin(b) * sin(a));
        // Bosses : somme de sinus, differente pour chaque rocher
        float f = (float)seed, n = 0, amp = 0.16f;
        for (int o = 1; o <= 4; ++o)
        {
            float k = 1.7f * o;
            n += amp * sin(d.x * k * 1.9f + f * 1.3f * o) * cos(d.z * k * 2.1f + f * 2.7f) * cos(d.y * k * 1.6f - f);
            amp *= 0.75f;
        }
        return d * (1.0f + n) * vec3(radius, height, radius);
    };
    Vertices v;
    for (int r = 0; r < rings; ++r)
        for (int s = 0; s < sides; ++s)
            quad(v, point(r, s), point(r, s + 1), point(r + 1, s + 1), point(r + 1, s), vec3(0));
    return upload(v);
}

// ---- Bateau : z de -3.6 (poupe) a 3.6 (proue)
static float hullWidth(float t) { return 1.35f * (1 - pow(max(t, 0.0f), 2.6f)) * (t < 0 ? 1 + 0.12f * t : 1.0f) + 0.02f; }
static float hullTop(float t) { return 0.95f + 0.75f * pow(max(t, 0.0f), 2.0f) + 0.15f * t * t; }

Mesh createHull()
{
    const int sections = 24, arc = 14;
    auto point = [&](int i, int j) {
        float t = 2.0f * i / sections - 1, a = pi<float>() * j / arc;
        float top = hullTop(t), keel = -0.8f + 0.7f * pow(max(t, 0.0f), 3.0f);
        float c = cos(a), s = sin(a);
        float x = (c < 0 ? -1 : 1) * pow(abs(c), 0.7f) * hullWidth(t);
        return vec3(x, top - (top - keel) * pow(max(s, 0.0f), 0.85f), 3.6f * t);
    };
    Vertices v;
    vec3 in(0, 0.6f, 0);
    for (int i = 0; i < sections; ++i)
        for (int j = 0; j < arc; ++j)
            quad(v, point(i, j), point(i + 1, j), point(i + 1, j + 1), point(i, j + 1), in);
    for (int j = 1; j + 1 < arc + 1; ++j)
        triangle(v, point(0, 0), point(0, j), point(0, j + 1), in);
    return upload(v);
}

Mesh createDeck()
{
    const int sections = 24;
    Vertices v;
    auto edge = [&](int i, float side) {
        float t = 2.0f * i / sections - 1;
        return vec3(side * (hullWidth(t) - 0.02f), hullTop(t) - 0.12f, 3.6f * t);
    };
    for (int i = 0; i < sections; ++i)
        quad(v, edge(i, -1), edge(i + 1, -1), edge(i + 1, 1), edge(i, 1), vec3(0, -20, 0));
    return upload(v);
}

Mesh createBeamCone(float len, float angleDegrees)
{
    const int sides = 64, rings = 12;
    float slope = tan(radians(angleDegrees));
    Vertices v;
    auto at = [&](int r, int s) {
        float z = 0.8f + (len - 0.8f) * r / rings, a = two_pi<float>() * s / sides;
        vec3 radial(cos(a), sin(a), 0);
        return Vertex{ radial * (z * slope) + vec3(0, 0, z), normalize(radial - vec3(0, 0, slope)) };
    };
    for (int r = 0; r < rings; ++r)
        for (int s = 0; s < sides; ++s)
        {
            Vertex A = at(r, s), B = at(r, s + 1), C = at(r + 1, s + 1), D = at(r + 1, s);
            v.insert(v.end(), { A, B, C, A, C, D });
        }
    return upload(v);
}

Mesh createGrid(float size, int cells)
{
    Vertices v;
    std::vector<GLuint> idx;
    for (int z = 0; z <= cells; ++z)
        for (int x = 0; x <= cells; ++x)
            v.push_back({ vec3(size * ((float)x / cells - 0.5f), 0, size * ((float)z / cells - 0.5f)), vec3(0, 1, 0) });
    for (int z = 0; z < cells; ++z)
        for (int x = 0; x < cells; ++x)
        {
            GLuint a = z * (cells + 1) + x, b = a + 1, c = a + cells + 1, d = c + 1;
            idx.insert(idx.end(), { a, c, b, b, c, d });
        }
    return upload(v, idx);
}
