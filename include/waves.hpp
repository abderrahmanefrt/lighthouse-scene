#pragma once
#include <glm/glm.hpp>

const int WAVE_COUNT = 5;
extern const glm::vec4 WAVES[WAVE_COUNT];   // direction (x, z), amplitude, longueur d'onde

// Hauteur de la mer au point (x, z)
float waterHeight(glm::vec2 point, float time);
