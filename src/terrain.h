#pragma once
#include "mesh.h"

namespace Engine::Renderer::Terrain {
// Compute the height of the terrain at x,z
float terrainHeight(float x, float z);

// Create a procedural terrain mesh with specified grid size and overall size
Mesh *createProceduralTerrain(int grid = 100, float size = 40.0f);
} // namespace Engine::Renderer::Terrain
