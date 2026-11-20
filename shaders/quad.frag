#version 430 core

in vec2 vUV;
out vec4 fragColor;

uniform mat4 u_invViewProj;
uniform vec3 u_cameraPos;
uniform float u_cameraDistToCenter; // <-- Новое
uniform float u_rs;                 // <-- Новое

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

    // 2. ЭФФЕКТ СФЕРИЧЕСКОГО СЖАТИЯ (когда мы внутри горизонта событий)
    if (u_cameraDistToCenter < u_rs) {
        // Направление строго на центр черной дыры
        vec3 toCenter = -normalize(u_cameraPos);
        
        // Рассчитываем, насколько сильно всё сжалось
        // 1.0 — мы только что пересекли горизонт
        // 0.0 — мы в сингулярности (полная темнота)
        float squeeze = clamp(u_cameraDistToCenter / u_rs, 0.0, 1.0);
        
        // КРИВАЯ СЖАТИЯ: 
        // Здесь можно менять степень, чтобы регулировать плавность (например, pow(squeeze, 2.0))
        squeeze = smoothstep(0.0, 1.0, squeeze); // Сделаем сжатие плавным
        
        // Мы хотим, чтобы звезды собирались в "шарик" прямо перед нами
        // Для этого мы не просто смешиваем с toCenter, а концентрируем лучи вокруг него.
        
        // Вектор, перпендикулярный направлению к центру (чтобы создавать "радиус" шарика)
        vec3 right = normalize(cross(toCenter, vec3(0.0, 1.0, 0.0)));
        vec3 up = normalize(cross(right, toCenter));
        
        // Берем исходное направление луча, но проецируем его на плоскость, 
        // перпендикулярную toCenter, чтобы получить его отклонение от центра
        vec3 originalOffset = rayDir - dot(rayDir, toCenter) * toCenter;
        
        // Умножаем это отклонение на squeeze. Чем ближе к нулю, тем меньше отклонение.
        // В итоге все лучи сходятся в одну точку (toCenter).
        // Коэффициент 5.0 делает "шарик" больше на старте. Можете его менять.
        rayDir = normalize(toCenter + originalOffset * squeeze * 5.0);
        
        // Дополнительно: если мы очень близко к центру (меньше 20% радиуса), 
        // можно принудительно сделать всё черным.
        if (squeeze < 0.2) {
            fragColor = vec4(0.0, 0.0, 0.0, 1.0);
            return;
        }
    }

    // 3. Параметры ЧД
    float rs = u_rs;
    vec3 pos = u_cameraPos;
    vec3 dir = rayDir;
    
    vec3 h_vec = cross(pos, dir);
    float h2 = dot(h_vec, h_vec);

    bool hitHorizon = false;

    // 4. Цикл интегрирования
    for (int i = 0; i < 200; i++) {
        float r = length(pos);
        
        if (r < rs) {
            hitHorizon = true;
            break;
        }
        
        if (r > 50.0) break; // Луч улетел далеко
        
        float dt = 0.1; 
        vec3 accel = -1.5 * rs * h2 * pos / pow(r, 5.0);
        
        dir += accel * dt;
        pos += dir * dt;
    }

    // 5. Определяем цвет
    if (hitHorizon) {
        fragColor = vec4(0.0, 0.0, 0.0, 1.0); // Черная тень
    } else {
        // Если мы внутри горизонта, то звезды должны померкнуть (сжаться в точку)
        float fade = 1.0;
        if (u_cameraDistToCenter < u_rs) {
            // Чем ближе к центру, тем темнее становятся звезды
            fade = clamp(u_cameraDistToCenter / u_rs, 0.0, 1.0);
        }
        
        vec3 starCol = getStarColor(normalize(dir));
        fragColor = vec4(starCol * fade, 1.0);
    }
}