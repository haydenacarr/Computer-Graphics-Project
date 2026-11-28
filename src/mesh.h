#pragma once

#include "data_structures.h"
#include <GL/glew.h>
#include <string>
#include <vector>

class Mesh {
public:
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  std::vector<Texture> textures;
  unsigned int VAO{0};
  int shellCount{1};
  float shellHeight{0.05f};

  Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
       std::vector<Texture> textures);
  ~Mesh();

  Mesh(const Mesh &) = delete;
  Mesh &operator=(const Mesh &) = delete;
  Mesh(Mesh &&other) noexcept;
  Mesh &operator=(Mesh &&other) noexcept;

  // Draw the mesh using the provided shader program ID
  void Draw(GLuint shaderID) const;

private:
  unsigned int VBO{0}, EBO{0};
  void setupMesh();
  void cleanup();
};
