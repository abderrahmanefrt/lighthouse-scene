// Projet de synthese d'image - M2 IV USTHB 2026/2027
// Le phare : le bateau evite les recifs seulement si le faisceau l'eclaire.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "boat.hpp"
#include "mesh.hpp"
#include "scene.hpp"
#include "shader.hpp"
#include "waves.hpp"

using namespace glm;

static const float BEAM_PITCH = 23.0f;       // inclinaison du faisceau vers la mer
static const float BEAM_PERIOD = 7.0f;       // secondes par tour
static const int SHADOW_SIZE = 2048;

// ---------------------------------------------------------------- Programme shader
struct Program
{
    GLuint id = 0;
    bool load(const char* vert, const char* frag)
    {
        id = LoadShaders((std::string("shaders/") + vert).c_str(), (std::string("shaders/") + frag).c_str());
        return id != 0;
    }
    void use() const { glUseProgram(id); }
    GLint loc(const char* n) const { return glGetUniformLocation(id, n); }
    void set(const char* n, int v) const { glUniform1i(loc(n), v); }
    void set(const char* n, float v) const { glUniform1f(loc(n), v); }
    void set(const char* n, vec2 v) const { glUniform2fv(loc(n), 1, &v[0]); }
    void set(const char* n, vec3 v) const { glUniform3fv(loc(n), 1, &v[0]); }
    void set(const char* n, const mat4& v) const { glUniformMatrix4fv(loc(n), 1, GL_FALSE, &v[0][0]); }
};

// ---------------------------------------------------------------- Framebuffers
struct Targets
{
    int width = 0, height = 0;
    GLuint msFbo = 0, msColor = 0, msDepth = 0;     // scene HDR anti-aliasee
    GLuint fbo[3] = {}, tex[3] = {};                // 0 : scene resolue, 1 et 2 : flou (demi-taille)

    void resize(int w, int h)
    {
        if (w == width && h == height)
            return;
        width = w;
        height = h;
        if (!msFbo)
        {
            glGenFramebuffers(1, &msFbo);
            glGenRenderbuffers(1, &msColor);
            glGenRenderbuffers(1, &msDepth);
            glGenFramebuffers(3, fbo);
            glGenTextures(3, tex);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, msFbo);
        glBindRenderbuffer(GL_RENDERBUFFER, msColor);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msColor);
        glBindRenderbuffer(GL_RENDERBUFFER, msDepth);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT24, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msDepth);
        check();
        for (int i = 0; i < 3; ++i)
        {
            int d = i ? 2 : 1;
            glBindTexture(GL_TEXTURE_2D, tex[i]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, std::max(w / d, 1), std::max(h / d, 1), 0, GL_RGBA, GL_FLOAT, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glBindFramebuffer(GL_FRAMEBUFFER, fbo[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex[i], 0);
            check();
        }
    }
    static void check()
    {
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            std::cerr << "Framebuffer incomplet" << std::endl;
    }
};

// ---------------------------------------------------------------- Etat de l'application
static Boat boat;
static bool lampOn = true, beamPaused = false, rain = true, followBoat = false;
static float beamAngle = 1.2f;

static const vec3 START_CAMERA(-14.0f, 9.0f, 58.0f);
static const float START_YAW = -72.0f, START_PITCH = -3.0f;
static vec3 camPos = START_CAMERA;
static float yaw = START_YAW, pitch = START_PITCH;
static double lastX, lastY;
static bool firstMouse = true;

static void onMouse(GLFWwindow*, double x, double y)
{
    if (!firstMouse)
    {
        yaw += (float)(x - lastX) * 0.1f;
        pitch = clamp(pitch - (float)(y - lastY) * 0.1f, -89.0f, 89.0f);
    }
    firstMouse = false;
    lastX = x;
    lastY = y;
}

static void onKey(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS)
        return;
    switch (key)
    {
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
    case GLFW_KEY_L: lampOn = !lampOn; break;
    case GLFW_KEY_SPACE: beamPaused = !beamPaused; break;
    case GLFW_KEY_P: rain = !rain; break;
    case GLFW_KEY_R: boat.reset(); break;
    case GLFW_KEY_C:
        followBoat = !followBoat;
        camPos = START_CAMERA;
        yaw = START_YAW;
        pitch = START_PITCH;
        break;
    }
}

static vec3 cameraDirection()
{
    float y = radians(yaw), p = radians(pitch);
    return vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p));
}

static void handleKeys(GLFWwindow* window, float dt)
{
    auto down = [&](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    vec3 dir = cameraDirection();
    vec3 right = normalize(cross(dir, vec3(0, 1, 0)));
    float step = 14.0f * dt;
    // Codes GLFW = position physique : sur un clavier AZERTY ce sont les touches Z Q S D
    if (down(GLFW_KEY_W)) camPos += dir * step;
    if (down(GLFW_KEY_S)) camPos -= dir * step;
    if (down(GLFW_KEY_D)) camPos += right * step;
    if (down(GLFW_KEY_A)) camPos -= right * step;
    camPos.y = std::max(camPos.y, 2.5f);

    if (down(GLFW_KEY_LEFT)) beamAngle -= 0.9f * dt;
    if (down(GLFW_KEY_RIGHT)) beamAngle += 0.9f * dt;
}

static float lightning(float time)
{
    // Un eclair toutes les 13 s environ, en deux impulsions
    float t = std::fmod(time + 4.0f, 13.0f);
    return rain ? std::exp(-t * 9.0f) + (t > 0.25f ? 0.7f * std::exp(-(t - 0.25f) * 7.0f) : 0.0f) : 0.0f;
}

static void drawModel(const Model& model, const mat4& base, const Program& p)
{
    for (const Part& part : model)
    {
        p.set("Model", base * part.transform);
        p.set("baseColor", part.color);
        p.set("material", part.material);
        p.set("emission", part.emission);
        part.mesh.draw();
    }
}

static void savePPM(const std::string& path, int w, int h)
{
    std::vector<unsigned char> px(w * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << w << " " << h << "\n255\n";
    for (int y = h - 1; y >= 0; --y)
        out.write((const char*)&px[y * w * 3], w * 3);
}

// ---------------------------------------------------------------- Programme principal
// Options pour faire des captures sans interaction :
//   scene --capture prefixe [--sans-lampe] [--suivre] t1 t2 ...   (instants en secondes, croissants)
int main(int argc, char** argv)
{
    std::string prefix;
    std::vector<float> captures;
    for (int i = 1; i < argc; ++i)
    {
        if (!strcmp(argv[i], "--capture") && i + 1 < argc) prefix = argv[++i];
        else if (!strcmp(argv[i], "--sans-lampe")) lampOn = false;
        else if (!strcmp(argv[i], "--suivre")) followBoat = true;
        else captures.push_back((float)atof(argv[i]));
    }
    const bool capturing = !prefix.empty();

    if (!glfwInit())
    {
        std::cerr << "GLFW non initialise" << std::endl;
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Le phare", NULL, NULL);
    if (!window)
    {
        std::cerr << "Creation de la fenetre impossible" << std::endl;
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(capturing ? 0 : 1);
    glfwSetKeyCallback(window, onKey);
    if (!capturing)
    {
        glfwSetCursorPosCallback(window, onMouse);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "GLAD non initialise" << std::endl;
        glfwTerminate();
        return 1;
    }

    Program object, water, shadow, sky, beam, rainProgram, splash, blur, final;
    if (!object.load("object.vert", "object.frag") || !water.load("water.vert", "water.frag")
        || !shadow.load("object.vert", "shadow.frag") || !sky.load("screen.vert", "sky.frag")
        || !beam.load("object.vert", "beam.frag") || !rainProgram.load("rain.vert", "rain.frag")
        || !splash.load("splash.vert", "splash.frag") || !blur.load("screen.vert", "blur.frag")
        || !final.load("screen.vert", "final.frag"))
    {
        std::cerr << "Erreur de shader (lancer le programme depuis la racine du projet)" << std::endl;
        glfwTerminate();
        return 1;
    }

    const Model lighthouse = createLighthouse(), island = createIsland(), reef = createReef(), ship = createBoatModel();
    const Mesh sea = createGrid(240.0f, 300), cone = createBeamCone(52.0f, 8.5f);
    const Mesh bulb = createLathe({ {0.0f, -0.5f}, {0.35f, -0.35f}, {0.5f, 0.0f}, {0.35f, 0.35f}, {0.0f, 0.5f} }, 16);
    GLuint emptyVao;
    glGenVertexArrays(1, &emptyVao);

    // Carte d'ombre vue depuis la lampe
    GLuint shadowFbo, shadowMap;
    glGenFramebuffers(1, &shadowFbo);
    glGenTextures(1, &shadowMap);
    glBindTexture(GL_TEXTURE_2D, shadowMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, SHADOW_SIZE, SHADOW_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    Targets::check();

    Targets targets;
    glEnable(GL_PROGRAM_POINT_SIZE);

    const vec3 moonDir = normalize(vec3(0.62f, 0.30f, -0.80f));
    const mat4 identity(1.0f);
    float time = 0.0f;
    size_t nextCapture = 0;
    Boat::State lastState = boat.state;
    const char* stateNames[] = { "cap sur les recifs !", "phare en vue, contournement", "naufrage" };

    double previous = glfwGetTime(), fpsStart = previous;
    int frames = 0;
    while (!glfwWindowShouldClose(window))
    {
        double now = glfwGetTime();
        float dt = capturing ? 1.0f / 60.0f : std::min((float)(now - previous), 0.05f);
        previous = now;
        time += dt;
        handleKeys(window, dt);

        // ---- Simulation
        if (!beamPaused)
            beamAngle += dt * 6.2831853f / BEAM_PERIOD;
        float cp = cos(radians(BEAM_PITCH));
        vec3 beamDir(cos(beamAngle) * cp, -sin(radians(BEAM_PITCH)), sin(beamAngle) * cp);

        bool lit = lampOn && beamTouches(LAMP_POSITION, beamDir, vec3(boat.pos.x, 1.5f, boat.pos.y));
        boat.update(dt, lit);
        if (boat.state != lastState)
        {
            lastState = boat.state;
            std::cout << "t = " << time << " s : " << stateNames[lastState] << std::endl;
        }
        ++frames;
        if (now - fpsStart >= 0.5)
        {
            int fps = (int)std::lround(frames / (now - fpsStart));
            glfwSetWindowTitle(window, (std::string("Le phare - ") + stateNames[lastState] + " - "
                                        + std::to_string(fps) + " images/s").c_str());
            fpsStart = now;
            frames = 0;
        }
        mat4 boatMatrix = boat.modelMatrix(time);

        // Au dela de l'instant voulu, inutile de dessiner les images intermediaires
        if (capturing)
        {
            if (nextCapture >= captures.size())
                break;
            if (time < captures[nextCapture])
                continue;
        }

        // Lanterne du bateau : rouge (danger) puis verte (route sure), eteinte une fois sous l'eau
        vec3 lanternPos = vec3(boatMatrix * vec4(BOAT_LANTERN, 1.0f));
        vec3 lanternColor = boat.state == Boat::Avoiding ? vec3(0.15f, 1.0f, 0.35f) : vec3(1.0f, 0.16f, 0.08f);
        lanternColor *= boat.state == Boat::Sinking ? clamp(1.0f - boat.sinkTime / 5.0f, 0.0f, 1.0f) : 1.0f;

        // ---- Camera
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0)      // fenetre reduite
        {
            glfwWaitEventsTimeout(0.1);
            continue;
        }
        vec3 eye = camPos, target = camPos + cameraDirection();
        if (followBoat)
        {
            vec3 f(boat.dir.x, 0, boat.dir.y), side(-f.z, 0, f.x), p(boat.pos.x, 0, boat.pos.y);
            eye = p - f * 13.0f + side * 6.0f + vec3(0, 6.0f, 0);
            target = p + f * 8.0f - side * 3.0f + vec3(0, 2.5f, 0);
        }
        eye.y = std::max(eye.y, waterHeight(vec2(eye.x, eye.z), time) + 1.0f);
        mat4 viewProjection = perspective(radians(45.0f), (float)width / height, 0.2f, 400.0f)
                            * lookAt(eye, target, vec3(0, 1, 0));
        mat4 lampSpace = perspective(radians(22.0f), 1.0f, 5.0f, 75.0f)
                       * lookAt(LAMP_POSITION, LAMP_POSITION + beamDir, vec3(0, 1, 0));

        // ---- Passe 1 : ombres du faisceau
        glEnable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo);
        glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
        glClear(GL_DEPTH_BUFFER_BIT);
        shadow.use();
        shadow.set("ViewProjection", lampSpace);
        drawModel(island, identity, shadow);
        drawModel(reef, identity, shadow);
        drawModel(ship, boatMatrix, shadow);

        // ---- Passe 2 : scene en HDR
        targets.resize(width, height);
        glBindFramebuffer(GL_FRAMEBUFFER, targets.msFbo);
        glViewport(0, 0, width, height);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, shadowMap);

        for (const Program* p : { &sky, &object, &water, &beam })
        {
            p->use();
            p->set("time", time);
            p->set("viewPos", eye);
            p->set("flash", lightning(time));
            p->set("moonDir", moonDir);
            p->set("lampPos", LAMP_POSITION);
            p->set("beamDir", beamDir);
            p->set("lampOn", lampOn ? 1.0f : 0.0f);
            p->set("lampSpace", lampSpace);
            p->set("shadowMap", 0);
            p->set("boatLightPos", lanternPos);
            p->set("boatLightColor", lanternColor);
            p->set("ViewProjection", viewProjection);
        }

        object.use();
        drawModel(lighthouse, identity, object);
        drawModel(island, identity, object);
        drawModel(reef, identity, object);
        drawModel(ship, boatMatrix, object);
        drawModel({ { bulb, translate(identity, LAMP_POSITION), lampOn ? vec3(1.0f, 0.85f, 0.55f) : vec3(0.05f), 0, lampOn ? 7.0f : 1.0f },
                    { bulb, scale(translate(identity, lanternPos), vec3(0.4f)), lanternColor, 0, 4.0f } }, identity, object);

        water.use();
        water.set("waveTime", time);
        water.set("gridOffset", floor(vec2(eye.x, eye.z) / 0.8f) * 0.8f);
        glUniform4fv(water.loc("waves"), WAVE_COUNT, &WAVES[0][0]);
        glUniform3fv(water.loc("rocks"), REEF_ROCKS + ISLAND_ROCKS, &ROCKS[0][0]);
        water.set("boatPos", boat.pos);
        water.set("boatDir", boat.dir);
        water.set("boatWake", boat.state == Boat::Sinking ? std::max(0.0f, 1.0f - boat.sinkTime / 3.0f) : 1.0f);
        sea.draw();

        // Ciel en dernier : seulement la ou rien n'a ete dessine
        glDepthFunc(GL_LEQUAL);
        sky.use();
        sky.set("InverseViewProjection", inverse(viewProjection));
        glBindVertexArray(emptyVao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glDepthFunc(GL_LESS);

        // Elements transparents : melange additif, sans ecrire la profondeur
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDepthMask(GL_FALSE);
        if (lampOn)
        {
            vec3 x = normalize(cross(vec3(0, 1, 0), beamDir));
            beam.use();
            beam.set("Model", mat4(vec4(x, 0), vec4(cross(beamDir, x), 0), vec4(beamDir, 0), vec4(LAMP_POSITION, 1)));
            cone.draw();
        }
        glBindVertexArray(emptyVao);
        if (boat.state == Boat::Sinking && boat.sinkTime < 3.2f)
        {
            splash.use();
            splash.set("ViewProjection", viewProjection);
            splash.set("origin", vec3(boat.pos.x + boat.dir.x * 3.4f, 0.3f, boat.pos.y + boat.dir.y * 3.4f));
            splash.set("age", boat.sinkTime);
            splash.set("pixelScale", height / (2.0f * tan(radians(22.5f))));
            glDrawArrays(GL_POINTS, 0, 500);
        }
        if (rain)
        {
            rainProgram.use();
            rainProgram.set("ViewProjection", viewProjection);
            rainProgram.set("viewPos", eye);
            rainProgram.set("time", time);
            rainProgram.set("flash", lightning(time));
            glDrawArrays(GL_LINES, 0, 2 * 5000);
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);

        // ---- Passe 3 : halo lumineux et image finale
        glBindFramebuffer(GL_READ_FRAMEBUFFER, targets.msFbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, targets.fbo[0]);
        glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

        glViewport(0, 0, std::max(width / 2, 1), std::max(height / 2, 1));
        blur.use();
        blur.set("image", 0);
        int source = 0;
        for (int i = 0; i < 8; ++i)
        {
            int dest = 1 + i % 2;
            float spread = 1.0f + i / 2;
            glBindFramebuffer(GL_FRAMEBUFFER, targets.fbo[dest]);
            glBindTexture(GL_TEXTURE_2D, targets.tex[source]);
            blur.set("extractBright", i == 0 ? 1 : 0);
            blur.set("direction", i % 2 ? vec2(0, spread) : vec2(spread, 0));
            glDrawArrays(GL_TRIANGLES, 0, 3);
            source = dest;
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, width, height);
        final.use();
        final.set("scene", 0);
        final.set("bloom", 1);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, targets.tex[source]);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, targets.tex[0]);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        if (capturing)
        {
            savePPM(prefix + std::to_string(nextCapture++) + ".ppm", width, height);
            GLenum error = glGetError();
            if (error)
                std::cerr << "Erreur OpenGL " << error << std::endl;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
