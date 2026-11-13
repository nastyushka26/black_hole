#version 430 core

in vec2 vUV;
out vec4 fragColor;

void main() {
    // Красим экран в градиент (Красный по X, Зеленый по Y)
    fragColor = vec4(vUV.x, vUV.y, 0.5, 1.0);
}