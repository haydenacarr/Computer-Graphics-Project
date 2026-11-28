#include "terrain.h"
#include "model.h"
#include <glm/gtc/noise.hpp>

// Compute the height of the terrain at x,z
float Engine::Renderer::Terrain::terrainHeight(float x, float z) {
  float h = 0.0f;
  h += glm::perlin(glm::vec2(x, z) * 0.08f) * 2.0f;
  h += glm::perlin(glm::vec2(x, z) * 0.20f) * 0.6f;
  h += glm::perlin(glm::vec2(x, z) * 0.50f) * 0.2f;
  return h;
}

// Create the terrain mesh
Mesh *Engine::Renderer::Terrain::createProceduralTerrain(int grid, float size) {
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  float half = size * 0.5f;
  float step = size / grid;

  // Generate vertices with positions, normals, and texture coordinates
  for (int z = 0; z <= grid; ++z) {
    for (int x = 0; x <= grid; ++x) {
      float wx = -half + x * step;
      float wz = -half + z * step;
      float wy = terrainHeight(wx, wz);

      // Smooth surface normal via central differences
      float eps = 0.1f;
      glm::vec3 normal = glm::normalize(glm::vec3(
          terrainHeight(wx - eps, wz) - terrainHeight(wx + eps, wz), 2.0f * eps,
          terrainHeight(wx, wz - eps) - terrainHeight(wx, wz + eps)));

      glm::vec2 uv((float)x / grid * 15.0f, (float)z / grid * 15.0f);
      vertices.push_back({{wx, wy, wz}, normal, uv});
    }
  }

  // Generate indices for the terrain mesh
  int stride = grid + 1;
  for (int z = 0; z < grid; ++z) {
    for (int x = 0; x < grid; ++x) {
      unsigned int i0 = z * stride + x;
      unsigned int i1 = (z + 1) * stride + x;
      unsigned int i2 = i0 + 1;
      unsigned int i3 = i1 + 1;
      indices.insert(indices.end(), {i0, i1, i2, i2, i1, i3});
    }
  }

  // Load the grass texture
  std::vector<Texture> textures;
  unsigned int texID = TextureFromFile("grass.jpeg", "../assets/");
  if (texID != 0)
    textures.push_back({texID, "texture_diffuse", "grass.jpeg"});

  return new Mesh(std::move(vertices), std::move(indices), std::move(textures));
}
