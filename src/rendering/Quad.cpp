#include "Quad.h"

void Quad::init() {
    float vertices[] = { 
        -1.0f, -1.0f, // левый нижний
         1.0f, -1.0f, // правый нижний
        -1.0f,  1.0f, // левый верхний
         1.0f,  1.0f  // правый верхний
    };
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    // √оворим OpenGL, как читать данные: индекс 0, 2 компоненты (x, y), тип float
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0); // ќтв€зываем VAO
}

void Quad::draw() {
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
}

void Quad::destroy() {
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}