#version 430 core

in vec2 vUV;
out vec4 fragColor;

uniform mat4 u_invViewProj;
uniform vec3 u_cameraPos;

// Функция псевдослучайных чисел (хэш)
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void main() {
    // 1. Восстанавливаем направление луча из экранных координат
    vec4 clip = vec4(vUV * 2.0 - 1.0, 1.0, 1.0);
    vec4 world = u_invViewProj * clip;
    vec3 rayDir = normalize(world.xyz / world.w - u_cameraPos);

    // 2. Переводим в сферические координаты
    // theta: от 0 (верх) до PI (низ)
    // phi: от -PI до PI (вокруг)
    float theta = acos(clamp(rayDir.y, -1.0, 1.0));
    float phi = atan(rayDir.z, rayDir.x);

    // 3. Создаем сетку (чем больше множитель, тем мельче звезды)
    vec2 uv = vec2(theta, phi) * 100.0;
    
    // 4. Разбиваем на ячейки
    vec2 cell = floor(uv);
    
    // 5. Получаем случайное число для этой ячейки
    float star = hash(cell);

    // 6. Если число больше порога - рисуем звезду
    // Порог 0.99 означает, что звезд будет примерно 1% от всех пикселей
    if (star > 0.99) {
        // Делаем звезды чуть более живыми (добавляем мерцание от расстояния до центра ячейки)
        vec2 posInCell = fract(uv);
        float dist = length(posInCell - 0.5);
        float brightness = smoothstep(0.5, 0.0, dist); // Ярче в центре ячейки
        
        // Разный цвет звезд (немного голубоватые или желтоватые)
        float colorVar = hash(cell + 1.0);
        vec3 starColor = mix(vec3(0.8, 0.9, 1.0), vec3(1.0, 1.0, 0.8), colorVar);
        
        fragColor = vec4(starColor * brightness, 1.0);
    } else {
        // Фон космоса (очень темный синий/черный)
        fragColor = vec4(0.0, 0.0, 0.02, 1.0);
    }
}