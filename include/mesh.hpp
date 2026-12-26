#pragma once
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>

struct Mesh
{
    GLuint vao = 0;
    GLsizei count = 0;
    bool indexed = false;
    void draw() const;
};

// Modelisation : toutes les formes de la scene sont construites par le code
Mesh createLathe(const std::vector<glm::vec2>& profile, int sides = 40);   // surface de revolution (rayon, y)
Mesh createBox(glm::vec3 size);                       // posee sur y = 0
Mesh createRoof(glm::vec3 size);                      // prisme triangulaire, faitage selon z
Mesh createRock(float radius, float height, int seed);
Mesh createHull();                                    // coque du bateau, proue vers +z
Mesh createDeck();
Mesh createBeamCone(float length, float angleDegrees); // sommet a l'origine, vers +z
Mesh createGrid(float size, int cells);
