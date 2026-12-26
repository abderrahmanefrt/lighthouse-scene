#pragma once
#include <vector>
#include "mesh.hpp"

struct Part
{
    Mesh mesh;
    glm::mat4 transform;
    glm::vec3 color;
    int material;     // voir shaders/object.frag
    float emission;
};
typedef std::vector<Part> Model;

const glm::vec3 LAMP_POSITION(0.0f, 16.2f, 0.0f);
const int REEF_ROCKS = 7, ISLAND_ROCKS = 4;
extern const glm::vec3 ROCKS[REEF_ROCKS + ISLAND_ROCKS];   // x, z, rayon ; recif puis ile

Model createLighthouse();   // tour, galerie, lanterne, maison du gardien
Model createIsland();
Model createReef();
Model createBoatModel();
const glm::vec3 BOAT_LANTERN(0.0f, 4.35f, -0.35f);   // position dans le repere du bateau
