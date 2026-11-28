#include "model.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <cstring>
#include <iostream>

Model::Model(const std::string &path, float x, float y, float z, bool gamma)
    : gammaCorrection(gamma), xyz{x, y, z} {
  loadModel(path);
}

// Destructor to clean up loaded textures
Model::~Model() {
  for (auto &tex : textures_loaded) {
    if (tex.id != 0) {
      glDeleteTextures(1, &tex.id);
      tex.id = 0;
    }
  }
}

// Draw the model by drawing each mesh
void Model::Draw(GLuint shaderID) const {
  for (const auto &mesh : meshes) {
    mesh.Draw(shaderID);
  }
}

// Load a model using Assimp
void Model::loadModel(const std::string &path) {
  Assimp::Importer importer;
  const aiScene *scene = importer.ReadFile(
      path, aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                aiProcess_FlipUVs | aiProcess_PreTransformVertices);

  if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
      !scene->mRootNode) {
    std::cerr << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
    return;
  }
  directory = path.substr(0, path.find_last_of('/'));
  processNode(scene->mRootNode, scene);
}

// Process a node in the Assimp scene graph
void Model::processNode(aiNode *node, const aiScene *scene) {
  for (unsigned int i = 0; i < node->mNumMeshes; i++) {
    aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
    meshes.push_back(processMesh(mesh, scene));
  }
  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    processNode(node->mChildren[i], scene);
  }
}

// Process the mesh
Mesh Model::processMesh(aiMesh *mesh, const aiScene *scene) {
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  std::vector<Texture> textures;

  // Process each vertex
  for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
    Vertex vertex;
    vertex.Position = {mesh->mVertices[i].x, mesh->mVertices[i].y,
                       mesh->mVertices[i].z};

    if (mesh->HasNormals()) {
      vertex.Normal = {mesh->mNormals[i].x, mesh->mNormals[i].y,
                       mesh->mNormals[i].z};
    } else {
      vertex.Normal = glm::vec3(0.0f);
    }

    if (mesh->mTextureCoords[0]) {
      vertex.TexCoords = {mesh->mTextureCoords[0][i].x,
                          mesh->mTextureCoords[0][i].y};
    } else {
      vertex.TexCoords = glm::vec2(0.0f);
    }

    vertices.push_back(vertex);
  }

  // Process each triangle and store the indices
  for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
    aiFace face = mesh->mFaces[i];
    for (unsigned int j = 0; j < face.mNumIndices; j++)
      indices.push_back(face.mIndices[j]);
  }

  // Process materials
  if (mesh->mMaterialIndex < scene->mNumMaterials) {
    aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

    auto diffuse = loadMaterialTextures(material, aiTextureType_DIFFUSE,
                                        "texture_diffuse");
    textures.insert(textures.end(), diffuse.begin(), diffuse.end());

    auto specular = loadMaterialTextures(material, aiTextureType_SPECULAR,
                                         "texture_specular");
    textures.insert(textures.end(), specular.begin(), specular.end());

    auto normal =
        loadMaterialTextures(material, aiTextureType_HEIGHT, "texture_normal");
    textures.insert(textures.end(), normal.begin(), normal.end());

    auto height =
        loadMaterialTextures(material, aiTextureType_AMBIENT, "texture_height");
    textures.insert(textures.end(), height.begin(), height.end());
  }

  return Mesh(std::move(vertices), std::move(indices), std::move(textures));
}

// Load textures from a material
std::vector<Texture> Model::loadMaterialTextures(aiMaterial *mat, aiTextureType type,
                                                 const std::string &typeName) {
  std::vector<Texture> textures;
  for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
    aiString str;
    mat->GetTexture(type, i, &str);

    // Check if the texture has already been loaded
    bool skip = false;
    for (const auto &loadedTex : textures_loaded) {
      if (std::strcmp(loadedTex.path.data(), str.C_Str()) == 0) {
        textures.push_back(loadedTex);
        skip = true;
        break;
      }
    }
    // Load the texture
    if (!skip) {
      unsigned int id = TextureFromFile(str.C_Str(), this->directory);
      if (id != 0) {
        Texture texture;
        texture.id = id;
        texture.type = typeName;
        texture.path = str.C_Str();
        textures.push_back(texture);
        textures_loaded.push_back(texture);
      }
    }
  }
  return textures;
}

// Load a texture from file
unsigned int TextureFromFile(const char *path, const std::string &directory) {
  std::string filename = directory + '/' + std::string(path);
  unsigned int textureID = 0;

  int width, height, nrComponents;
  unsigned char *data =
      stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
  if (data) {
    GLenum format = GL_RGB;
    if (nrComponents == 1)
      format = GL_RED;
    else if (nrComponents == 4)
      format = GL_RGBA;

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
                 GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
  } else {
    std::cerr << "Texture failed to load at path: " << path << "\n"
              << "  tried: " << filename << "\n"
              << "  reason: " << stbi_failure_reason() << std::endl;
  }
  return textureID;
}
