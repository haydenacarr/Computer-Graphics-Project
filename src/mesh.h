#pragma once

#include <GL/glew.h>
#include <vector>
#include <string>
#include "data_structures.h"

class Mesh {
public:
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  std::vector<Texture> textures;
  unsigned int VAO{0};

  Mesh(std::vector<Vertex> vertices,
       std::vector<unsigned int> indices,
       std::vector<Texture> textures);
  ~Mesh();

  Mesh(const Mesh &) = delete;
  Mesh &operator=(const Mesh &) = delete;
  Mesh(Mesh &&other) noexcept;
  Mesh &operator=(Mesh &&other) noexcept;

  void Draw(GLuint shaderID) const;

private:
  unsigned int VBO{0}, EBO{0};
  void setupMesh();
  void cleanup();
};
