#version 430 core

in vec2 vUV;
out vec4 fragColor;

uniform mat4 u_invViewProj;
uniform vec3 u_cameraPos;

// Функция псевдослучайных чисел (хэш) для звезд
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

// Функция для рисования звезд по направлению луча
vec3 getStarColor(vec3 dir) {
    float theta = acos(clamp(dir.y, -1.0, 1.0));
    float phi = atan(dir.z, dir.x);
    vec2 uv = vec2(theta, phi) * 100.0;
    vec2 cell = floor(uv);
    
    float star = hash(cell);
    if (star > 0.99) {
        vec2 posInCell = fract(uv);
        float dist = length(posInCell - 0.5);
        float brightness = smoothstep(0.5, 0.0, dist);
        float colorVar = hash(cell + 1.0);
        vec3 starColor = mix(vec3(0.8, 0.9, 1.0), vec3(1.0, 1.0, 0.8), colorVar);
        return starColor * brightness * 2.0; // Делаем звезды ярче
    }
    return vec3(0.0, 0.0, 0.02); // Фон
}

void main() {
    // 1. Восстанавливаем направление луча из камеры
    vec4 clip = vec4(vUV * 2.0 - 1.0, 1.0, 1.0);
    vec4 world = u_invViewProj * clip;
    vec3 rayDir = normalize(world.xyz / world.w - u_cameraPos);

    // 2. Параметры черной дыры
    float rs = 1.0; // Радиус Шварцшильда
    
    // Текущая позиция луча
    vec3 pos = u_cameraPos;
    // Текущее направление луча
    vec3 dir = rayDir;
    
    // Начальный момент импульса (сохраняется вдоль траектории)
    vec3 h_vec = cross(pos, dir);
    float h2 = dot(h_vec, h_vec); // Квадрат момента

    // 3. Интегрируем траекторию луча
    bool hitHorizon = false;
    bool escaped = false;
    
    // Делаем 200 шагов интегрирования
    for (int i = 0; i < 200; i++) {
        float r = length(pos);
        
        // Если луч упал в черную дыру (пересек горизонт)
        if (r < rs) {
            hitHorizon = true;
            break;
        }
        
        // Если луч улетел очень далеко, считаем что он ушел на бесконечность
        if (r > 50.0) {
            escaped = true;
            break;
        }
        
        // Уравнение геодезической: ускорение направлено к центру
        // a = - (3/2) * rs * h2 / r^5 * pos
        // Но для удобства шага dt используем нормализованное ускорение
        float dt = 0.1; 
        vec3 accel = -1.5 * rs * h2 * pos / pow(r, 5.0);
        
        // Обновляем скорость и позицию (метод Эйлера)
        dir += accel * dt;
        pos += dir * dt;
    }

    // 4. Определяем цвет пикселя
    if (hitHorizon) {
        // Луч упал в ЧД - черная тень
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
    } else {
        // Луч улетел - рисуем звезды в направлении, куда он в итоге улетел
        // (используем финальное направление луча)
        fragColor = vec4(getStarColor(normalize(dir)), 1.0);
    }
}