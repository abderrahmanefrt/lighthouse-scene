#include <stdio.h>
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <stdlib.h>
#include <string.h>

#include <glad/glad.h>
#include "shader.hpp"

using namespace std;

static bool readFileToString(const char* path, string& outCode)
{
    ifstream stream(path, ios::in);
    if (!stream.is_open())
    {
        string alt1 = string("shader/") + path;
        stream.open(alt1.c_str(), ios::in);
    }
    if (!stream.is_open())
    {
        string alt2 = string("../") + path;
        stream.open(alt2.c_str(), ios::in);
    }
    if (!stream.is_open())
    {
        string alt3 = string("../shader/") + path;
        stream.open(alt3.c_str(), ios::in);
    }

    if (!stream.is_open())
        return false;

    string line = "";
    while (getline(stream, line))
    {
        // #include "fichier" : insere un fichier du dossier shaders/ (GLSL ne le permet pas)
        size_t first = line.find('"'), last = line.rfind('"');
        if (line.compare(0, 8, "#include") == 0 && first < last)
        {
            string name = "shaders/" + line.substr(first + 1, last - first - 1);
            if (!readFileToString(name.c_str(), outCode))
                return false;
        }
        else
            outCode += "\n" + line;
    }

    stream.close();
    return true;
}

GLuint LoadShaders(const char * vertex_file_path, const char * fragment_file_path){

    GLuint VertexShaderID = glCreateShader(GL_VERTEX_SHADER);
    GLuint FragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);

    string VertexShaderCode;
    if (!readFileToString(vertex_file_path, VertexShaderCode))
    {
        printf("Impossible d'ouvrir le vertex shader : %s !\n", vertex_file_path);
        return 0;
    }

    string FragmentShaderCode;
    if (!readFileToString(fragment_file_path, FragmentShaderCode))
    {
        printf("Impossible d'ouvrir le fragment shader : %s !\n", fragment_file_path);
        return 0;
    }

    GLint Result = GL_FALSE;
    int InfoLogLength;

    // Compiler le Vertex Shader
    printf("Compilation du Vertex Shader : %s\n", vertex_file_path);
    char const * VertexSourcePointer = VertexShaderCode.c_str();
    glShaderSource(VertexShaderID, 1, &VertexSourcePointer , NULL);
    glCompileShader(VertexShaderID);

    glGetShaderiv(VertexShaderID, GL_COMPILE_STATUS, &Result);
    glGetShaderiv(VertexShaderID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){
        std::vector<char> VertexShaderErrorMessage(InfoLogLength+1);
        glGetShaderInfoLog(VertexShaderID, InfoLogLength, NULL, &VertexShaderErrorMessage[0]);
        printf("%s\n", &VertexShaderErrorMessage[0]);
    }

    // Compiler le Fragment Shader
    printf("Compilation du Fragment Shader : %s\n", fragment_file_path);
    char const * FragmentSourcePointer = FragmentShaderCode.c_str();
    glShaderSource(FragmentShaderID, 1, &FragmentSourcePointer , NULL);
    glCompileShader(FragmentShaderID);

    glGetShaderiv(FragmentShaderID, GL_COMPILE_STATUS, &Result);
    glGetShaderiv(FragmentShaderID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){
        std::vector<char> FragmentShaderErrorMessage(InfoLogLength+1);
        glGetShaderInfoLog(FragmentShaderID, InfoLogLength, NULL, &FragmentShaderErrorMessage[0]);
        printf("%s\n", &FragmentShaderErrorMessage[0]);
    }

    // Lier le programme
    printf("Liaison du programme shader\n");
    GLuint ProgramID = glCreateProgram();
    glAttachShader(ProgramID, VertexShaderID);
    glAttachShader(ProgramID, FragmentShaderID);
    glLinkProgram(ProgramID);

    glGetProgramiv(ProgramID, GL_LINK_STATUS, &Result);
    glGetProgramiv(ProgramID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){
        std::vector<char> ProgramErrorMessage(InfoLogLength+1);
        glGetProgramInfoLog(ProgramID, InfoLogLength, NULL, &ProgramErrorMessage[0]);
        printf("%s\n", &ProgramErrorMessage[0]);
    }

    if (Result == GL_FALSE)
    {
        glDeleteProgram(ProgramID);
        return 0;
    }

    glDetachShader(ProgramID, VertexShaderID);
    glDetachShader(ProgramID, FragmentShaderID);

    glDeleteShader(VertexShaderID);
    glDeleteShader(FragmentShaderID);

    return ProgramID;
}
