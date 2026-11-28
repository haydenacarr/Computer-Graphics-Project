#pragma once

#include <GL/glew.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "data_structures.h"
#include "mesh.h"

unsigned int TextureFromFile(const char *path, const std::string &directory);

// Model class that loads and manages 3D models using Assimp
class Model {
public:
  std::vector<Texture> textures_loaded;
  std::vector<Mesh> meshes;
  std::string directory;
  bool gammaCorrection;
  std::vector<float> xyz;

  Model(const std::string &path, float x, float y, float z, bool gamma = false);
  ~Model();

  // Draw the model by drawing each mesh
  void Draw(GLuint shaderID) const;

private:
  // Load a model using Assimp
  void loadModel(const std::string &path);
  // Process a node in the Assimp scene graph
  void processNode(aiNode *node, const aiScene *scene);
  // Process the mesh
  Mesh processMesh(aiMesh *mesh, const aiScene *scene);
  // Load textures from a material
  std::vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type,
                                            const std::string &typeName);
};
