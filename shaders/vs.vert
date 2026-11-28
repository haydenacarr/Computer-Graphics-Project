#version 330

layout(location = 0) in vec3 vertex_position;
layout(location = 1) in vec3 vertex_normal;
layout(location = 2) in vec2 vertex_texture;

out vec2 Texture;
out vec3 vNormal;
out vec3 vPosition;
out vec3 vLocalPos;
out float vShellLayer;

uniform mat4 view;
uniform mat4 proj;
uniform mat4 model;
uniform int shellCount;
uniform float shellHeight;
uniform vec2 terrainPullXZ;
uniform float terrainPullHeight;

void main() {
    // Calculate the shell layer
    if (shellCount > 1) {
        vShellLayer = float(gl_InstanceID) / float(shellCount - 1);
    } else {
        vShellLayer = 0.0;
    }

    // Base position and normal
    vec3 basePos = vertex_position;
    vec3 n = length(vertex_normal) > 0.0 ? normalize(vertex_normal) : vec3(0.0, 1.0, 0.0);

    // Terrain pull effect
    if (terrainPullHeight > 0.001) {
        vec2 offset = basePos.xz - terrainPullXZ;
        float dist = length(offset);
        float dome = smoothstep(4.5, 0.0, dist);
        basePos.y += dome * terrainPullHeight;

        // Adjust the normal based on the terrain pull
        if (dist > 0.001 && dist < 4.5) {
            float t = clamp((4.5 - dist) / 4.5, 0.0, 1.0);
            float dHeight_dDist = terrainPullHeight * (-6.0 * t * (1.0 - t) / 4.5);
            vec2 grad = dHeight_dDist * (offset / dist);
            n = normalize(n + vec3(-grad.x, 0.0, -grad.y));
        }
    }

    // Extrude the vertex position based on the shell layer
    vec3 extrudedPos = basePos + n * (vShellLayer * shellHeight);
    vec4 worldPos = model * vec4(extrudedPos, 1.0);
    vPosition = vec3(worldPos);
    vLocalPos = basePos;
    vNormal = mat3(transpose(inverse(model))) * n;
    Texture = vertex_texture;

    gl_Position = proj * view * worldPos;
}