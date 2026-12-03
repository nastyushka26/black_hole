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

// 3D шум для турбулентности диска
float noise3D(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    
    float n = mix(
        mix(mix(hash(i.xy), hash(i.xy + vec2(1,0)), f.x),
            mix(hash(i.xy + vec2(0,1)), hash(i.xy + vec2(1,1)), f.x), f.y),
        mix(mix(hash(i.xy + vec2(0,1) + i.z), hash(i.xy + vec2(1,1) + i.z), f.x),
            mix(hash(i.xy + vec2(1,0) + i.z), hash(i.xy + vec2(1,1) + i.z), f.x), f.y),
        f.z
    );
    return n;
}

// Звёзды (оставим как было)
vec3 getStarColor(vec3 dir) {
    dir = normalize(dir);
    vec3 absDir = abs(dir);
    vec2 uv;
    float face;
    if (absDir.x >= absDir.y && absDir.x >= absDir.z) {
        uv = vec2(dir.z / absDir.x, dir.y / absDir.x);
        face = dir.x > 0.0 ? 0.0 : 1.0;
    } else if (absDir.y >= absDir.x && absDir.y >= absDir.z) {
        uv = vec2(dir.x / absDir.y, dir.z / absDir.y);
        face = dir.y > 0.0 ? 2.0 : 3.0;
    } else {
        uv = vec2(dir.x / absDir.z, dir.y / absDir.z);
        face = dir.z > 0.0 ? 4.0 : 5.0;
    }
    
    uv = uv * 0.5 + 0.5;
    float scale = 200.0;
    vec2 cell = floor(uv * scale);
    vec2 faceOffset = vec2(face * 17.0, face * 31.0);
    vec2 cellWithOffset = cell + faceOffset;
    
    if (hash(cellWithOffset) > 0.975) {
        vec2 starPos = (cell + 0.5) / scale;
        float d = length(uv - starPos);
        float radius = 0.15 / scale;
        float core = 1.0 - smoothstep(radius * 0.7, radius * 1.3, d);
        float colorVar = hash(cellWithOffset + 3.7);
        vec3 starColor;
        if (colorVar < 0.12)      starColor = vec3(0.62, 0.78, 1.0);
        else if (colorVar < 0.32) starColor = vec3(0.82, 0.89, 1.0);
        else if (colorVar < 0.68) starColor = vec3(1.0, 0.91, 0.72);
        else if (colorVar < 0.88) starColor = vec3(1.0, 0.69, 0.46);
        else                      starColor = vec3(1.0, 0.48, 0.39);
        float intensity = 0.48 + hash(cellWithOffset + 1.0) * 0.28;
        return starColor * core * intensity;
    }
    return vec3(0.0, 0.0, 0.0015);
}


float geodesicAccel(float u, float rs) {
    return 1.5 * rs * u * u - u;
}

void rk4GeodesicStep(inout float u, inout float du, float stepPhi, float rs) {
    float k1u = du;
    float k1v = geodesicAccel(u, rs);

    float u2 = u + 0.5 * stepPhi * k1u;
    float v2 = du + 0.5 * stepPhi * k1v;
    float k2u = v2;
    float k2v = geodesicAccel(u2, rs);

    float u3 = u + 0.5 * stepPhi * k2u;
    float v3 = du + 0.5 * stepPhi * k2v;
    float k3u = v3;
    float k3v = geodesicAccel(u3, rs);

    float u4 = u + stepPhi * k3u;
    float v4 = du + stepPhi * k3v;
    float k4u = v4;
    float k4v = geodesicAccel(u4, rs);

    u += (stepPhi / 6.0) * (k1u + 2.0*k2u + 2.0*k3u + k4u);
    du += (stepPhi / 6.0) * (k1v + 2.0*k2v + 2.0*k3v + k4v);
}

vec3 geodesicDirection(vec3 eR0, vec3 eT0, float phi, float u, float du, float h) {
    float c = cos(phi);
    float s = sin(phi);
    vec3 eR = eR0 * c + eT0 * s;
    vec3 eT = -eR0 * s + eT0 * c;
    return normalize((-h * du) * eR + (h * u) * eT);
}

void main() {
    vec4 clip = vec4(vUV * 2.0 - 1.0, 1.0, 1.0);
    vec4 world = u_invViewProj * clip;
    vec3 rayDir = normalize(world.xyz / world.w - u_cameraPos);
    float rs = max(u_rs, 0.0001);
    float cameraRadius = length(u_cameraPos);

    // --- ЭФФЕКТ СЖАТИЯ ВНЕШНЕГО МИРА ВНУТРИ ГОРИЗОНТА ---
    if (cameraRadius < rs) {
        // Направление "наружу" (от сингулярности к горизонту)
        vec3 outward = normalize(u_cameraPos);
        
        // Прогресс падения: 1.0 на горизонте, 0.0 в сингулярности
        float progress = clamp(cameraRadius / rs, 0.0, 1.0); 
        
        // Вычисляем угол между лучом и направлением наружу
        float cosAngle = clamp(dot(rayDir, outward), -1.0, 1.0);
        float angle = acos(cosAngle);
        
        // Угол конуса, в который сжимается всё небо.
        // На горизонте конус широкий (0.6 рад), в центре — 0 (полная тьма).
        float maxConeAngle = 0.7 * smoothstep(0.0, 1.0, progress);
        
        // Если луч попадает в этот конус (то есть смотрит "наружу" или рядом)
        if (angle < maxConeAngle) {
            // Коэффициент сжатия: чем ближе к центру, тем сильнее сжимаем
            float squeezeFactor = 1.0 - progress;
            
            // Масштабируем угол: в центре конуса (angle=0) — без изменений,
            // на краю конуса — сильно сжимаем.
            // Чем больше множитель, тем сильнее сжатие.
            float mappedAngle = angle * (1.0 + squeezeFactor * 8.0);
            
            // Строим новое направление для выборки звезд
            vec3 tangent = rayDir - cosAngle * outward;
            float tangentLen = length(tangent);
            vec3 finalDir = outward;
            
            if (tangentLen > 0.0001) {
                tangent /= tangentLen;
                finalDir = normalize(outward * cos(mappedAngle) + tangent * sin(mappedAngle));
            }
            
            // Плавный край конуса
            float edge = 1.0 - smoothstep(maxConeAngle * 0.8, maxConeAngle, angle);
            
            // Рисуем звезды
            fragColor = vec4(getStarColor(finalDir) * edge, 1.0);
        } else {
            // Вне конуса — чернота
            fragColor = vec4(0.0, 0.0, 0.0, 1.0);
        }
        return;
    }

    // Фотонное кольцо рассчитывается ниже, после трассировки луча.

    // --- ТОЧНАЯ ФОРМА НУЛЕВОЙ ГЕОДЕЗИЧЕСКОЙ ТРАЕКТОРИИ ШВАРЦШИЛЬДА ---
    // Аккреционный диск физически остаётся плоским (y = 0).
    // Верхняя и нижняя дуги появляются из-за того, что лучи огибают ЧД
    // и пересекают заднюю часть диска с другой стороны чёрной тени.
    vec3 eR0 = normalize(u_cameraPos);
    float radialDir = dot(eR0, rayDir);
    vec3 hVec = cross(u_cameraPos, rayDir);
    // Impact parameter for a static observer at finite radius in Schwarzschild spacetime.
    float fCamera = max(1.0 - rs / max(cameraRadius, rs * 1.001), 1e-5);
    float h = length(hVec) / sqrt(fCamera);

    bool hitHorizon = false;
    bool hitDisk = false;
    vec3 diskColor = vec3(0.0);
    vec3 outgoingDir = rayDir;

    // Почти радиальные лучи (включая центральный пиксель).
    // Для них угловая переменная phi вырождается.
    if (h < 0.0005 * rs) {
        if (radialDir < 0.0) {
            hitHorizon = true;
        } else {
            outgoingDir = rayDir;
        }
    } else {
        vec3 eH = normalize(cross(u_cameraPos, rayDir));
        vec3 eT0 = normalize(cross(eH, eR0));

        float u = 1.0 / max(cameraRadius, 0.0001);
        float du = -radialDir / h;
        float phi = 0.0;

        vec3 prevPos = u_cameraPos;
        vec3 prevDir = rayDir;

        // Достаточно длинная дуга интегрирования, чтобы луч мог обогнуть ЧД
        // и вернуться к плоскости диска с дальней стороны.
        for (int i = 0; i < 2200; ++i) {
            float r = 1.0 / max(u, 1e-7);

            if (r <= rs * 1.0005) {
                hitHorizon = true;
                break;
            }
            if (r > 250.0 || u <= 1.0 / 250.0) {
                outgoingDir = prevDir;
                break;
            }

            // Меньший шаг возле фотонной сферы r = 1.5 rs.
            float dPhi = (r < rs * 8.0) ? 0.0045 : 0.012;
            float nextU = u;
            float nextDu = du;
            rk4GeodesicStep(nextU, nextDu, dPhi, rs);

            // Защита от численного переполнения у горизонта.
            if (nextU >= 1.0 / rs || nextU <= 0.0) {
                if (nextU >= 1.0 / rs) hitHorizon = true;
                else outgoingDir = prevDir;
                break;
            }

            float nextPhi = phi + dPhi;
            float c = cos(nextPhi);
            float s = sin(nextPhi);
            vec3 eR = eR0 * c + eT0 * s;
            vec3 eT = -eR0 * s + eT0 * c;

            vec3 nextPos = eR / nextU;
            vec3 nextDir = geodesicDirection(eR0, eT0, nextPhi, nextU, nextDu, h);

            // Проверяем каждое пересечение плоскости диска y = 0.
            if (prevPos.y * nextPos.y < 0.0) {
                float t = clamp(-prevPos.y / (nextPos.y - prevPos.y), 0.0, 1.0);
                vec3 hitPoint = mix(prevPos, nextPos, t);
                float distToCenter = length(hitPoint.xz);

                if (distToCenter > rs * 2.8 && distToCenter < rs * 14.0) {
                    hitDisk = true;

                    float normDist = (distToCenter - rs * 2.8) / (rs * 14.0 - rs * 2.8);
                    float turb = noise3D(hitPoint * 1.4) * 0.55
                               + noise3D(hitPoint * 3.8) * 0.30
                               + noise3D(hitPoint * 9.0) * 0.15;

                    float innerGlow = 1.0 - smoothstep(0.0, 0.55, normDist);
                    float outerFade = 1.0 - smoothstep(0.72, 1.0, normDist);
                    float density = (0.42 + 0.58 * smoothstep(0.28, 0.78, turb))
                                  * (0.48 + 0.52 * innerGlow) * outerFade;

                    float temp = pow(1.0 / (normDist + 0.18), 0.62);
                    vec3 hotColor = vec3(1.0, 0.95, 0.9);
                    vec3 midColor = vec3(1.0, 0.7, 0.3);
                    vec3 coldColor = vec3(0.6, 0.2, 0.05);

                    vec3 baseColor;
                    if (temp > 1.0)
                        baseColor = mix(midColor, hotColor, clamp(temp - 1.0, 0.0, 1.0));
                    else
                        baseColor = mix(coldColor, midColor, clamp(temp, 0.0, 1.0));

                    // Используем локальное направление фотона в точке излучения,
                    // а не исходное направление луча у камеры.
                    vec3 localPhotonDir = normalize(mix(prevDir, nextDir, t));
                    vec3 velocityDir = normalize(cross(vec3(0.0, 1.0, 0.0), hitPoint));
                    float dopplerFactor = dot(velocityDir, localPhotonDir);
                    float dopplerBrightness = pow(max(0.12, 1.0 + dopplerFactor * 0.85), 2.0);

                    float redshift = sqrt(max(1.0 - rs / max(distToCenter, rs * 1.001), 0.0));
                    vec3 redShifted = vec3(baseColor.r,
                                           baseColor.g * redshift,
                                           baseColor.b * redshift * redshift);

                    float radialBrightness = 1.0 / (0.35 + normDist * 1.7);
                    diskColor = redShifted * dopplerBrightness * density
                              * radialBrightness * 2.6;
                    break;
                }
            }

            prevPos = nextPos;
            prevDir = nextDir;
            u = nextU;
            du = nextDu;
            phi = nextPhi;
            outgoingDir = nextDir;
        }
    }

    // --- ФИНАЛЬНЫЙ ЦВЕТ ---
    if (hitDisk) {
        // Сохраняем детали в ярком белом ядре диска.
        vec3 mappedDisk = vec3(1.0) - exp(-max(diskColor, vec3(0.0)) * 0.85);
        fragColor = vec4(mappedDisk, 1.0);
        return;
    }
    if (hitHorizon) {
        // Луч пересёк горизонт событий: тень чёрной дыры остаётся чёрной.
        fragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    vec3 background = getStarColor(normalize(outgoingDir));

    // Никакое отдельное нарисованное кольцо не добавляем:
    // изображение формируется трассировкой лучей и пересечениями с диском.
    vec3 finalColor = background;
    // Мягкое тональное сжатие, чтобы яркие участки не превращались в плоское белое пятно.
    finalColor = vec3(1.0) - exp(-finalColor * 1.15);
    fragColor = vec4(finalColor, 1.0);
}