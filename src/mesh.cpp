#include "mesh.h"

Mesh::Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
           std::vector<Texture> textures)
    : vertices(std::move(vertices)), indices(std::move(indices)),
      textures(std::move(textures)) {
  setupMesh();
}

Mesh::~Mesh() { cleanup(); }

Mesh::Mesh(Mesh &&other) noexcept
    : vertices(std::move(other.vertices)), indices(std::move(other.indices)),
      textures(std::move(other.textures)), VAO(other.VAO), VBO(other.VBO),
      EBO(other.EBO) {
  other.VAO = other.VBO = other.EBO = 0;
}

Mesh &Mesh::operator=(Mesh &&other) noexcept {
  if (this != &other) {
    cleanup();
    vertices = std::move(other.vertices);
    indices = std::move(other.indices);
    textures = std::move(other.textures);
    VAO = other.VAO;
    VBO = other.VBO;
    EBO = other.EBO;
    other.VAO = other.VBO = other.EBO = 0;
  }
  return *this;
}

void Mesh::cleanup() {
  if (EBO)
    glDeleteBuffers(1, &EBO);
  if (VBO)
    glDeleteBuffers(1, &VBO);
  if (VAO)
    glDeleteVertexArrays(1, &VAO);
  VAO = VBO = EBO = 0;
}

void Mesh::setupMesh() {
  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);

  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
               vertices.data(), GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
               indices.data(), GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);

  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, Normal));

  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, TexCoords));

  glBindVertexArray(0);
}

void Mesh::Draw(const GLuint shaderID) const {
  static unsigned int fallbackTex = 0;

  // If no textures are provided use a fallback (added due to errors)
  if (fallbackTex == 0) {
    unsigned char white[4] = {255, 255, 255, 255};
    glGenTextures(1, &fallbackTex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fallbackTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  }

  unsigned int diffuseNr = 1;
  unsigned int specularNr = 1;
  unsigned int normalNr = 1;
  unsigned int heightNr = 1;
  unsigned int unit = 0;

  // Bind each texture to the appropriate texture unit and set the uniform
  for (unsigned int i = 0; i < textures.size(); i++) {
    if (textures[i].id == 0)
      continue;

    glActiveTexture(GL_TEXTURE0 + unit);

    std::string number;
    const std::string &name = textures[i].type;
    if (name == "texture_diffuse")
      number = std::to_string(diffuseNr++);
    else if (name == "texture_specular")
      number = std::to_string(specularNr++);
    else if (name == "texture_normal")
      number = std::to_string(normalNr++);
    else if (name == "texture_height")
      number = std::to_string(heightNr++);

    glUniform1i(glGetUniformLocation(shaderID, (name + number).c_str()), unit);
    glBindTexture(GL_TEXTURE_2D, textures[i].id);
    unit++;
  }

  if (diffuseNr == 1) {
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(shaderID, "texture_diffuse1"), 0);
    glBindTexture(GL_TEXTURE_2D, fallbackTex);
  }

  glUniform1i(glGetUniformLocation(shaderID, "hasTexture"), diffuseNr > 1);
  glUniform1i(glGetUniformLocation(shaderID, "hasSpecular"), specularNr > 1);

  // Set shell parameters for the shader (if there are any)
  glUniform1i(glGetUniformLocation(shaderID, "shellCount"), shellCount);
  glUniform1f(glGetUniformLocation(shaderID, "shellHeight"), shellHeight);

  glBindVertexArray(VAO);
  glDrawElementsInstanced(GL_TRIANGLES, static_cast<unsigned int>(indices.size()),
                          GL_UNSIGNED_INT, nullptr, shellCount);
  glBindVertexArray(0);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, fallbackTex);
}
