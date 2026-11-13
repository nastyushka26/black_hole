#pragma once
#include <glad/glad.h>

class Quad {
public:
    void init();
    void draw();
    void destroy();

private:
    GLuint vao = 0;
    GLuint vbo = 0;
};