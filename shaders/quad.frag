#version 430 core

in vec2 vUV;
out vec4 fragColor;

uniform mat4 u_invViewProj;
uniform vec3 u_cameraPos;
uniform float u_cameraDistToCenter;
uniform float u_rs;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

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
        return starColor * brightness * 2.0;
    }
    return vec3(0.0, 0.0, 0.02);
}

void main() {
    // 1. Восстанавливаем начальное направление луча
    vec4 clip = vec4(vUV * 2.0 - 1.0, 1.0, 1.0);
    vec4 world = u_invViewProj * clip;
    vec3 rayDir = normalize(world.xyz / world.w - u_cameraPos);

    // 2. ЭФФЕКТ СЖАТИЯ (из Дня 2)
    if (u_cameraDistToCenter < u_rs) {
        vec3 toCenter = -normalize(u_cameraPos);
        float squeeze = clamp(u_cameraDistToCenter / u_rs, 0.0, 1.0);
        squeeze = smoothstep(0.0, 1.0, squeeze); 
        
        vec3 right = normalize(cross(toCenter, vec3(0.0, 1.0, 0.0)));
        vec3 up = normalize(cross(right, toCenter));
        vec3 originalOffset = rayDir - dot(rayDir, toCenter) * toCenter;
        
        rayDir = normalize(toCenter + originalOffset * squeeze * 5.0);
        
        if (squeeze < 0.2) {
            fragColor = vec4(0.0, 0.0, 0.0, 1.0);
            return;
        }
    }

    // 3. Параметры
    float rs = u_rs;
    vec3 pos = u_cameraPos;
    vec3 dir = rayDir;
    
    vec3 h_vec = cross(pos, dir);
    float h2 = dot(h_vec, h_vec);

    bool hitHorizon = false;
    bool hitDisk = false;
    vec4 diskColor = vec4(0.0);

    // 4. Цикл интегрирования
    for (int i = 0; i < 200; i++) {
        float r = length(pos);
        
        if (r < rs) {
            hitHorizon = true;
            break;
        }
        if (r > 50.0) break; 
        
        // --- ПРОВЕРКА ПЕРЕСЕЧЕНИЯ С ДИСКОМ ---
        // Если луч пересек плоскость y = 0 (сверху вниз или снизу вверх)
        // Мы проверяем знак Y на текущем и следующем шаге.
        float dt = 0.1; 
        vec3 accel = -1.5 * rs * h2 * pos / pow(r, 5.0);
        
        // Предсказываем следующую позицию
        vec3 nextPos = pos + dir * dt;
        
        // Если знаки Y разные (пересекли плоскость)
        if (sign(pos.y) != sign(nextPos.y) && abs(pos.y) > 0.001) {
            // Находим точку пересечения (интерполяция)
            float t = -pos.y / (nextPos.y - pos.y);
            vec3 hitPoint = mix(pos, nextPos, t);
            
            // Расстояние от центра до точки пересечения
            float distToCenter = length(hitPoint.xz); // x и z, так как y=0
            
            // Если точка лежит в пределах диска (от 3.0 до 15.0)
            if (distToCenter > rs * 3.0 && distToCenter < rs * 15.0) {
                hitDisk = true;
                
                // --- РАСКРАСКА ДИСКА ---
                // Нормализуем расстояние для градиента (0.0 у внутреннего края, 1.0 у внешнего)
                float normDist = (distToCenter - rs * 3.0) / (rs * 15.0 - rs * 3.0);
                
                // Цвет: горячий белый/голубой в центре, холодный оранжевый/красный снаружи
                vec3 hotColor = vec3(1.0, 0.9, 0.7); // Бело-желтый
                vec3 coldColor = vec3(1.0, 0.3, 0.0); // Оранжево-красный
                vec3 color = mix(hotColor, coldColor, normDist);
                
                // Эффект Доплера (ярче с одной стороны)
                // Упрощенно: смотрим на угол между нормалью диска и лучом
                // Диск вращается, одна сторона к нам, другая от нас.
                // Вектор скорости на диске (по окружности)
                vec3 velocityDir = normalize(cross(vec3(0.0, 1.0, 0.0), hitPoint));
                // Насколько луч сонаправлен с движением
                float doppler = dot(velocityDir, dir);
                // Делаем ярче ту сторону, которая к нам движется
                float brightness = 1.0 + doppler * 0.5; 
                
                diskColor = vec4(color * brightness, 1.0);
                break; // Дальше не летим, мы попали в диск
            }
        }
        
        // Обновляем позицию и направление (продолжаем полет)
        dir += accel * dt;
        pos = nextPos;
    }

    // 5. Финальный цвет
    if (hitDisk) {
        fragColor = diskColor; // Если попали в диск - рисуем его
    } else if (hitHorizon) {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0); // Тень ЧД
    } else {
        // Звезды
        float fade = 1.0;
        if (u_cameraDistToCenter < u_rs) {
            fade = clamp(u_cameraDistToCenter / u_rs, 0.0, 1.0);
        }
        fragColor = vec4(getStarColor(normalize(dir)) * fade, 1.0);
    }
}