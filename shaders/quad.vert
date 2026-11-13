#version 430 core

layout(location = 0) in vec2 aPos;
out vec2 vUV;

void main() {
    // Переводим координаты из [-1, 1] в [0, 1] для передачи во фрагментный шейдер
    vUV = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}