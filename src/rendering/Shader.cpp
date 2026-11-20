#include "Shader.h"
#include <fstream>
#include <sstream>
#include <iostream>

// Вспомогательная функция для чтения файла в строку
static std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "ERROR: Could not open shader file: " << path << std::endl;
        return "";
    }
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

GLuint Shader::compileShader(const std::string& path, GLenum type) {
    std::string source = readFile(path);
    const char* src = source.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    // Проверка на ошибки компиляции
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "ERROR: Shader compilation failed (" << path << ")\n" << infoLog << std::endl;
    }
    return shader;
}

bool Shader::compileFromFiles(const std::string& vertPath, const std::string& fragPath) {
    GLuint vert = compileShader(vertPath, GL_VERTEX_SHADER);
    GLuint frag = compileShader(fragPath, GL_FRAGMENT_SHADER);

    program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    // Проверка на ошибки линковки
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "ERROR: Shader linking failed\n" << infoLog << std::endl;
    }

    // Шейдеры можно удалять после линковки
    glDeleteShader(vert);
    glDeleteShader(frag);

    return success == GL_TRUE;
}

void Shader::setMat4(const std::string& name, const glm::mat4& mat) {
    GLint loc = glGetUniformLocation(program, name.c_str());
    if (loc == -1) {
        std::cerr << "WARNING: uniform not found: " << name << std::endl;
        return;
    }
    glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(mat));
}

void Shader::setFloat(const std::string& name, float value) {
    GLint loc = glGetUniformLocation(program, name.c_str());
    if (loc == -1) { std::cerr << "WARNING: uniform not found: " << name << std::endl; return; }
    glUniform1f(loc, value);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) {
    GLint loc = glGetUniformLocation(program, name.c_str());
    if (loc == -1) {
        std::cerr << "WARNING: uniform not found: " << name << std::endl;
        return;
    }
    glUniform3fv(loc, 1, glm::value_ptr(value));
}

void Shader::use() const {
    glUseProgram(program);
}

void Shader::destroy() {
    glDeleteProgram(program);
}