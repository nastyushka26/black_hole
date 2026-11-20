#pragma once
#include <glad/glad.h>
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/fwd.hpp>
#include <glm/gtc/type_ptr.hpp>

class Shader {
public:
    bool compileFromFiles(const std::string& vertPath, const std::string& fragPath);
    void use() const;
    void destroy();
    void setMat4(const std::string& name, const glm::mat4& mat);
    void setVec3(const std::string& name, const glm::vec3& value);
    void setFloat(const std::string& name, float value);

private:
    GLuint program = 0;
    GLuint compileShader(const std::string& path, GLenum type);
};