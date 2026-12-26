#pragma once
#include <glm/glm.hpp>

// Recif : zone dangereuse sur la route du bateau
const glm::vec2 REEF_CENTER(9.0f, 22.0f);
const float REEF_RADIUS = 5.0f;

const float BEAM_ANGLE = 9.0f;    // demi-angle utile du faisceau (degres)
const float BEAM_RANGE = 44.0f;   // portee utile

// Le faisceau eclaire-t-il ce point ?
bool beamTouches(glm::vec3 lamp, glm::vec3 beamDir, glm::vec3 point);

class Boat
{
public:
    enum State { Sailing, Avoiding, Sinking };

    Boat() { reset(); }
    void reset();
    void update(float dt, bool lit);          // lit : eclaire par le phare
    glm::mat4 modelMatrix(float time) const;  // pose sur les vagues

    State state;
    glm::vec2 pos, dir;
    float sinkTime;   // duree depuis le choc

private:
    void startAvoiding();
    glm::vec2 curve[2][4];   // deux courbes de Bezier cubiques
    int segment;
    float t;
};
