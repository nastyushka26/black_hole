#pragma once
#include <glad/glad.h>
#include <string>

class ShaderProgram {
public:
    bool compileFromFiles(const std::string& vertPath, const std::string& fragPath);
    void use() const;
    void destroy();

private:
    GLuint program = 0;
    GLuint compileShader(const std::string& path, GLenum type);
};