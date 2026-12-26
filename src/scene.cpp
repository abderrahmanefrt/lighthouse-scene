#include "scene.hpp"
#include "boat.hpp"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

using namespace glm;

static mat4 at(float x, float y, float z, float angle = 0, vec3 axis = vec3(0, 1, 0))
{
    return rotate(translate(mat4(1.0f), vec3(x, y, z)), radians(angle), axis);
}

static Mesh cylinder(float radius, float height, int sides = 12)
{
    return createLathe({ {0.0f, 0.0f}, {radius, 0.0f}, {radius, height}, {0.0f, height} }, sides);
}

const vec3 ROCKS[REEF_ROCKS + ISLAND_ROCKS] = {
    // Recif : autour de REEF_CENTER, dans REEF_RADIUS
    vec3(9.0f, 22.0f, 2.6f), vec3(6.3f, 20.6f, 1.6f), vec3(11.6f, 23.4f, 1.9f), vec3(6.6f, 24.0f, 1.3f),
    vec3(10.8f, 19.4f, 1.4f), vec3(8.6f, 25.6f, 1.1f), vec3(12.8f, 21.0f, 1.0f),
    // Ile
    vec3(-1.5f, -1.0f, 9.5f), vec3(6.0f, 3.0f, 4.0f), vec3(-9.0f, 4.0f, 3.4f), vec3(2.5f, 8.0f, 2.2f),
};

Model createReef()
{
    const float heights[REEF_ROCKS] = { 3.6f, 2.3f, 2.8f, 1.7f, 2.0f, 1.5f, 1.4f };
    Model m;
    for (int i = 0; i < REEF_ROCKS; ++i)
        m.push_back({ createRock(ROCKS[i].z * 1.1f, heights[i], i + 3), at(ROCKS[i].x, -0.4f, ROCKS[i].y, 50.0f * i),
                      vec3(0.21f, 0.20f, 0.20f), 1, 0 });
    return m;
}

Model createIsland()
{
    const vec3 stone(0.24f, 0.22f, 0.20f);
    Model m;
    const float heights[ISLAND_ROCKS] = { 3.2f, 2.6f, 2.4f, 2.0f };
    const int seeds[ISLAND_ROCKS] = { 1, 2, 5, 8 };
    for (int i = 0; i < ISLAND_ROCKS; ++i)
    {
        vec3 r = ROCKS[REEF_ROCKS + i];
        m.push_back({ createRock(r.z, heights[i], seeds[i]), at(r.x, i == 0 ? -0.4f : -0.5f, r.y), stone, 1, 0 });
    }
    return m;
}

Model createLighthouse()
{
    const vec3 dark(0.07f, 0.08f, 0.10f), white(0.75f, 0.73f, 0.68f), warm(1.0f, 0.62f, 0.25f);
    Model m;
    // Tour, galerie
    m.push_back({ createLathe({ {2.5f, 0.0f}, {2.5f, 0.5f}, {2.1f, 0.7f}, {1.75f, 5.0f}, {1.5f, 9.0f}, {1.4f, 12.4f} }),
                  at(0, 2.0f, 0), white, 2, 0 });
    m.push_back({ createLathe({ {1.4f, 0.0f}, {2.2f, 0.5f}, {2.2f, 0.75f}, {0.0f, 0.75f} }), at(0, 14.1f, 0), dark, 0, 0 });
    // Garde-corps
    Mesh post = cylinder(0.035f, 0.9f, 6);
    for (int i = 0; i < 16; ++i)
    {
        float a = radians(360.0f * i / 16);
        m.push_back({ post, at(2.08f * cos(a), 14.85f, 2.08f * sin(a)), dark, 0, 0 });
    }
    Mesh rail = createLathe({ {2.05f, 0.0f}, {2.12f, 0.0f}, {2.12f, 0.06f}, {2.05f, 0.06f}, {2.05f, 0.0f} });
    m.push_back({ rail, at(0, 15.72f, 0), dark, 0, 0 });
    m.push_back({ rail, at(0, 15.30f, 0), dark, 0, 0 });
    // Lanterne : montants, optique et toit
    Mesh bar = cylinder(0.05f, 2.3f, 6);
    for (int i = 0; i < 8; ++i)
    {
        float a = radians(45.0f * i);
        m.push_back({ bar, at(1.15f * cos(a), 14.85f, 1.15f * sin(a)), dark, 0, 0 });
    }
    m.push_back({ cylinder(1.2f, 0.35f, 32), at(0, 14.85f, 0), dark, 0, 0 });
    m.push_back({ createLathe({ {1.5f, 0.0f}, {1.45f, 0.12f}, {0.8f, 0.75f}, {0.15f, 1.15f}, {0.05f, 2.1f}, {0.0f, 2.1f} }),
                  at(0, 17.1f, 0), vec3(0.45f, 0.06f, 0.05f), 0, 0 });
    // Porte et fenetres eclairees, face a la mer (+z)
    m.push_back({ createBox(vec3(1.0f, 1.9f, 0.3f)), at(0, 2.5f, 2.1f), vec3(0.16f, 0.09f, 0.05f), 0, 0 });
    m.push_back({ createBox(vec3(0.45f, 0.8f, 0.2f)), at(0, 6.8f, 1.72f), warm, 0, 1.6f });
    m.push_back({ createBox(vec3(0.42f, 0.75f, 0.2f)), at(0, 10.6f, 1.47f), warm, 0, 1.6f });
    // Maison du gardien
    m.push_back({ createBox(vec3(3.6f, 2.4f, 4.4f)), at(-4.6f, 1.9f, 0.2f, 90), white, 0, 0 });
    m.push_back({ createRoof(vec3(4.2f, 1.7f, 5.0f)), at(-4.6f, 4.3f, 0.2f, 90), vec3(0.30f, 0.09f, 0.06f), 0, 0 });
    m.push_back({ createBox(vec3(0.6f, 1.6f, 0.6f)), at(-6.0f, 4.9f, -0.5f), vec3(0.28f, 0.14f, 0.10f), 0, 0 });
    m.push_back({ createBox(vec3(0.7f, 0.8f, 0.1f)), at(-5.6f, 2.9f, 2.01f), warm, 0, 1.4f });
    m.push_back({ createBox(vec3(0.7f, 0.8f, 0.1f)), at(-3.7f, 2.9f, 2.01f), warm, 0, 1.4f });
    return m;
}

Model createBoatModel()
{
    const vec3 wood(0.42f, 0.27f, 0.15f), white(0.72f, 0.72f, 0.68f), metal(0.12f, 0.12f, 0.13f);
    Model m;
    m.push_back({ createHull(), mat4(1.0f), vec3(0.08f, 0.22f, 0.36f), 0, 0 });
    m.push_back({ createDeck(), mat4(1.0f), wood, 3, 0 });
    // Cabine
    m.push_back({ createBox(vec3(1.6f, 1.6f, 1.9f)), at(0, 0.8f, -1.3f), white, 0, 0 });
    m.push_back({ createBox(vec3(1.9f, 0.14f, 2.3f)), at(0, 2.4f, -1.25f), vec3(0.45f, 0.08f, 0.05f), 0, 0 });
    const vec3 warm(1.0f, 0.62f, 0.25f);
    m.push_back({ createBox(vec3(1.2f, 0.5f, 0.06f)), at(0, 1.6f, -0.34f), warm, 0, 0.9f });
    m.push_back({ createBox(vec3(0.06f, 0.5f, 1.1f)), at(0.8f, 1.6f, -1.3f), warm, 0, 0.9f });
    m.push_back({ createBox(vec3(0.06f, 0.5f, 1.1f)), at(-0.8f, 1.6f, -1.3f), warm, 0, 0.9f });
    // Mat, bome, caisses
    m.push_back({ cylinder(0.07f, 3.4f), at(0, 0.85f, -0.05f), metal, 0, 0 });
    m.push_back({ cylinder(0.05f, 2.6f), at(0, 2.9f, 0.0f, 62, vec3(1, 0, 0)), metal, 0, 0 });
    m.push_back({ createBox(vec3(0.7f, 0.5f, 0.7f)), at(0.45f, 0.83f, 0.9f, 15), wood, 0, 0 });
    m.push_back({ createBox(vec3(0.6f, 0.4f, 0.6f)), at(-0.45f, 0.83f, 1.3f, -20), wood, 0, 0 });
    return m;
}
