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

    // 2. ЭФФЕКТ СЖАТИЯ (когда мы внутри горизонта событий)
    if (u_cameraDistToCenter < u_rs) {
        vec3 toCenter = -normalize(u_cameraPos);
        // 1.0 — мы на горизонте (все нормально), 0.0 — мы в центре (все в точку)
        float squeeze = clamp(u_cameraDistToCenter / u_rs, 0.0, 1.0);
        squeeze = squeeze * squeeze; // чтобы более плавно сжатие пространства отталяющегося происходило
        // Плавно смешиваем нормальный луч с лучом в центр
        rayDir = normalize(mix(toCenter, rayDir, squeeze));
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