// Projet de synthese d'image - M2 IV USTHB 2026/2027
// Base de depart : sol + objet OBJ, textures, eclairement de Phong, camera libre.

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.hpp"
#include "objload.hpp"

using namespace glm;

// ---------------------------------------------------------------- Maillage
struct Mesh
{
    GLuint vao = 0;
    GLsizei count = 0;
};

static void addAttribute(GLuint index, GLint size, const void* data, size_t bytes)
{
    GLuint vbo;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, bytes, data, GL_STATIC_DRAW);
    glEnableVertexAttribArray(index);
    glVertexAttribPointer(index, size, GL_FLOAT, GL_FALSE, 0, (void*)0);
}

static Mesh createMesh(const std::vector<vec3>& pos, const std::vector<vec3>& normals,
                       const std::vector<vec2>& uvs)
{
    Mesh m;
    m.count = (GLsizei)pos.size();
    glGenVertexArrays(1, &m.vao);
    glBindVertexArray(m.vao);
    addAttribute(0, 3, pos.data(), pos.size() * sizeof(vec3));
    addAttribute(1, 3, normals.data(), normals.size() * sizeof(vec3));
    addAttribute(2, 2, uvs.data(), uvs.size() * sizeof(vec2));
    glBindVertexArray(0);
    return m;
}

static Mesh createGround(float half, float repeat)
{
    std::vector<vec3> pos = { {-half, 0, half}, {half, 0, half},  {half, 0, -half},
                              {-half, 0, half}, {half, 0, -half}, {-half, 0, -half} };
    std::vector<vec3> normals(6, vec3(0, 1, 0));
    std::vector<vec2> uvs = { {0, 0}, {repeat, 0}, {repeat, repeat},
                              {0, 0}, {repeat, repeat}, {0, repeat} };
    return createMesh(pos, normals, uvs);
}

// ---------------------------------------------------------------- Texture .raw 128x128 RGB (TP 8)
static GLuint loadRawTexture(const char* path)
{
    const int size = 128;
    std::vector<char> data(size * size * 3);
    std::ifstream file(path, std::ios::binary);
    if (!file.read(data.data(), data.size()))
    {
        std::cerr << "Texture illisible : " << path << std::endl;
        return 0;
    }

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return id;
}

// ---------------------------------------------------------------- Camera libre
static vec3 camPos(0.0f, 2.5f, 7.0f);
static float yaw = -90.0f, pitch = -15.0f;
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
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

static vec3 cameraDirection()
{
    float y = radians(yaw), p = radians(pitch);
    return vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p));
}

static void moveCamera(GLFWwindow* window, float dt)
{
    vec3 dir = cameraDirection();
    vec3 right = normalize(cross(dir, vec3(0, 1, 0)));
    auto down = [&](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    float step = 4.0f * dt;
    // Codes GLFW = position physique : sur un clavier AZERTY ce sont les touches Z Q S D
    if (down(GLFW_KEY_W)) camPos += dir * step;
    if (down(GLFW_KEY_S)) camPos -= dir * step;
    if (down(GLFW_KEY_D)) camPos += right * step;
    if (down(GLFW_KEY_A)) camPos -= right * step;
}

// ---------------------------------------------------------------- Programme principal
int main()
{
    if (!glfwInit())
    {
        std::cerr << "GLFW non initialise" << std::endl;
        return 1;
    }
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Projet de synthese d'image", NULL, NULL);
    if (!window)
    {
        std::cerr << "Creation de la fenetre impossible" << std::endl;
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetKeyCallback(window, onKey);
    glfwSetCursorPosCallback(window, onMouse);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "GLAD non initialise" << std::endl;
        glfwTerminate();
        return 1;
    }

    GLuint program = LoadShaders("shaders/scene.vert", "shaders/scene.frag");
    std::vector<vec3> pos, normals;
    std::vector<vec2> uvs;
    if (!program || !loadOBJ("assets/models/torus.obj", pos, uvs, normals))
    {
        std::cerr << "Lancer le programme depuis la racine du projet" << std::endl;
        glfwTerminate();
        return 1;
    }

    Mesh object = createMesh(pos, normals, uvs);
    Mesh ground = createGround(10.0f, 10.0f);
    GLuint texGround = loadRawTexture("assets/textures/herbe.raw");
    GLuint texObject = loadRawTexture("assets/textures/damier.raw");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glClearColor(0.53f, 0.73f, 0.90f, 1.0f);

    auto uniform = [&](const char* name) { return glGetUniformLocation(program, name); };
    auto draw = [&](const Mesh& mesh, GLuint texture, const mat4& model)
    {
        glUniformMatrix4fv(uniform("Model"), 1, GL_FALSE, &model[0][0]);
        glBindTexture(GL_TEXTURE_2D, texture);
        glBindVertexArray(mesh.vao);
        glDrawArrays(GL_TRIANGLES, 0, mesh.count);
    };

    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window))
    {
        double now = glfwGetTime();
        float dt = std::min((float)(now - previous), 0.05f);
        previous = now;
        moveCamera(window, dt);

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        mat4 projection = perspective(radians(45.0f), (float)width / (float)std::max(height, 1), 0.1f, 100.0f);
        mat4 view = lookAt(camPos, camPos + cameraDirection(), vec3(0, 1, 0));

        glUseProgram(program);
        glUniformMatrix4fv(uniform("Projection"), 1, GL_FALSE, &projection[0][0]);
        glUniformMatrix4fv(uniform("View"), 1, GL_FALSE, &view[0][0]);
        glUniform3f(uniform("lightPos"), 4.0f, 6.0f, 4.0f);
        glUniform3f(uniform("lightColor"), 1.0f, 1.0f, 1.0f);
        glUniform3fv(uniform("viewPos"), 1, &camPos[0]);
        glUniform1i(uniform("ourTexture"), 0);

        draw(ground, texGround, mat4(1.0f));
        mat4 model = translate(mat4(1.0f), vec3(0, 1.3f, 0));
        model = rotate(model, (float)now, vec3(0, 1, 0));
        draw(object, texObject, rotate(model, radians(60.0f), vec3(1, 0, 0)));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
