#version 430 core
in vec2 vUV;
out vec4 fragColor;

uniform mat4 u_invViewProj;
uniform vec3 u_cameraPos;

void main() {
    vec4 clipCoords = vec4(vUV * 2.0 - 1.0, 1.0, 1.0);
    vec4 worldCoords = u_invViewProj * clipCoords;
    worldCoords /= worldCoords.w;
    
    vec3 rayDir = normalize(worldCoords.xyz - u_cameraPos);
    fragColor = vec4(rayDir * 0.5 + 0.5, 1.0); 
}