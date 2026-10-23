#define GL_SILENCE_DEPRECATION

#include <GL/glew.h>
#include <SDL2/SDL.h>
#include <assimp/cimport.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

#define BUFFER_OFFSET(i) ((void *)(i))
// #define MESH_NAME "../assets/monkeyhead_smooth.dae"
#define MESH_NAME "../assets/model.dae"
// #define MESH_NAME "../assets/puppet_rigged_with_mixamo/scene.gltf"

struct ModelData {
  size_t mPointCount = 0;
  std::vector<glm::vec3> mVertices;
  std::vector<glm::vec3> mNormals;
  std::vector<glm::vec2> mTextureCoords;
};

GLuint shaderProgramID;
ModelData mesh_data;
GLuint vao = 0;
GLuint loc1, loc2;
GLfloat rotate_y = 0.0f;
GLfloat move_x = 0.0f;
GLfloat move_y = 0.0f;
GLfloat move_z = 0.0f;
GLfloat scale = 1.0f;
int width = 800, height = 600;

ModelData load_mesh(const char *file_name) {
  ModelData modelData;
  const aiScene *scene = aiImportFile(
      file_name, aiProcess_Triangulate | aiProcess_PreTransformVertices);

  if (!scene) {
    fprintf(stderr, "ERROR: reading mesh %s\n", file_name);
    return modelData;
  }

  printf("Loaded: %i meshes\n", scene->mNumMeshes);

  for (unsigned int m_i = 0; m_i < scene->mNumMeshes; m_i++) {
    const aiMesh *mesh = scene->mMeshes[m_i];
    modelData.mPointCount += mesh->mNumVertices;
    for (unsigned int v_i = 0; v_i < mesh->mNumVertices; v_i++) {
      if (mesh->HasPositions()) {
        const aiVector3D *vp = &(mesh->mVertices[v_i]);
        modelData.mVertices.push_back(glm::vec3(vp->x, vp->y, vp->z));
      }
      if (mesh->HasNormals()) {
        const aiVector3D *vn = &(mesh->mNormals[v_i]);
        modelData.mNormals.push_back(glm::vec3(vn->x, vn->y, vn->z));
      }
      if (mesh->HasTextureCoords(0)) {
        const aiVector3D *vt = &(mesh->mTextureCoords[0][v_i]);
        modelData.mTextureCoords.push_back(glm::vec2(vt->x, vt->y));
      }
    }
  }

  aiReleaseImport(scene);
  return modelData;
}

namespace Engine::Renderer::Core {
char *readShaderSource(const char *shaderFile) {
  FILE *fp = fopen(shaderFile, "rb");
  if (!fp)
    return nullptr;
  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  fseek(fp, 0, SEEK_SET);
  char *buf = new char[size + 1];
  fread(buf, 1, size, fp);
  buf[size] = '\0';
  fclose(fp);
  return buf;
}

static void AddShader(GLuint program, const char *file, GLenum type) {
  char *src = readShaderSource(file);
  if (!src) {
    std::cerr << "Could not read shader file: " << file << std::endl;
    exit(1);
  }
  GLuint sh = glCreateShader(type);
  glShaderSource(sh, 1, &src, nullptr);
  glCompileShader(sh);
  GLint success;
  glGetShaderiv(sh, GL_COMPILE_STATUS, &success);
  if (!success) {
    GLchar log[1024];
    glGetShaderInfoLog(sh, 1024, nullptr, log);
    std::cerr << "Shader compile error (" << file << "): " << log << std::endl;
    exit(1);
  }
  glAttachShader(program, sh);
  delete[] src;
}

GLuint CompileShaders() {
  GLuint program = glCreateProgram();
  AddShader(program, "../shaders/vs.vert", GL_VERTEX_SHADER);
  AddShader(program, "../shaders/fs.frag", GL_FRAGMENT_SHADER);

  glLinkProgram(program);
  GLint success;
  glGetProgramiv(program, GL_LINK_STATUS, &success);
  if (!success) {
    GLchar log[1024];
    glGetProgramInfoLog(program, 1024, nullptr, log);
    std::cerr << "Link error: " << log << std::endl;
    exit(1);
  }

  glUseProgram(program);
  return program;
}

void generateObjectBufferMesh() {
  mesh_data = load_mesh(MESH_NAME);

  GLuint vp_vbo, vn_vbo;
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);

  glGenBuffers(1, &vp_vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vp_vbo);
  glBufferData(GL_ARRAY_BUFFER, mesh_data.mVertices.size() * sizeof(glm::vec3),
               mesh_data.mVertices.data(), GL_STATIC_DRAW);

  glGenBuffers(1, &vn_vbo);
  glBindBuffer(GL_ARRAY_BUFFER, vn_vbo);
  glBufferData(GL_ARRAY_BUFFER, mesh_data.mNormals.size() * sizeof(glm::vec3),
               mesh_data.mNormals.data(), GL_STATIC_DRAW);

  loc1 = glGetAttribLocation(shaderProgramID, "vertex_position");
  loc2 = glGetAttribLocation(shaderProgramID, "vertex_normal");

  glEnableVertexAttribArray(loc1);
  glBindBuffer(GL_ARRAY_BUFFER, vp_vbo);
  glVertexAttribPointer(loc1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

  glEnableVertexAttribArray(loc2);
  glBindBuffer(GL_ARRAY_BUFFER, vn_vbo);
  glVertexAttribPointer(loc2, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

  glBindVertexArray(0);
}
}; // namespace Engine::Renderer::Core

namespace Engine::Renderer {
GLuint generateObjectBuffer(GLfloat vertices[], GLfloat colors[]) {
  GLuint numVertices = 3;
  // Genderate 1 generic buffer object, called VBO
  GLuint VBO;
  glGenBuffers(1, &VBO);
  // In OpenGL, we bind (make active) the handle to a target name and then
  // execute commands on that target Buffer will contain an array of vertices
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  // After binding, we now fill our object with data, everything in "Vertices"
  // goes to the GPU
  glBufferData(GL_ARRAY_BUFFER, numVertices * 7 * sizeof(GLfloat), NULL,
               GL_STATIC_DRAW);
  // if you have more data besides vertices (e.g., vertex colours or normals),
  // use glBufferSubData to tell the buffer when the vertices array ends and
  // when the colors start
  glBufferSubData(GL_ARRAY_BUFFER, 0, numVertices * 3 * sizeof(GLfloat),
                  vertices);
  glBufferSubData(GL_ARRAY_BUFFER, numVertices * 3 * sizeof(GLfloat),
                  numVertices * 4 * sizeof(GLfloat), colors);

  return VBO;
}

// Generates a VAO and returns it -- made for lab 1
GLuint generateObjectArray(GLuint VBO, GLfloat vertices[]) {
  GLuint numVertices = 3;
  GLuint VAO;
  glGenVertexArrays(1, &VAO);
  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, numVertices * 3 * sizeof(GLfloat), vertices,
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);

  return VAO;
}

// Generates a VAO and returns it -- made for lab 2
GLuint generateObjectArrayColour(GLuint VBO, GLfloat vertices[]) {
  GLuint numVertices = 3;
  GLuint VAO;
  glGenVertexArrays(1, &VAO);
  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, numVertices * 6 * sizeof(GLfloat), vertices,
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);

  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);

  return VAO;
}

void linkCurrentBuffertoShader(GLuint shaderProgramID) {
  GLuint numVertices = 3;
  // find the location of the variables that we will be using in the shader
  // program
  GLuint positionID = glGetAttribLocation(shaderProgramID, "vPosition");
  GLuint colorID = glGetAttribLocation(shaderProgramID, "vColor");
  // Have to enable this
  glEnableVertexAttribArray(positionID);
  // Tell it where to find the position data in the currently active buffer (at
  // index positionID)
  glVertexAttribPointer(positionID, 3, GL_FLOAT, GL_FALSE, 0, 0);
  // Similarly, for the color data.
  glEnableVertexAttribArray(colorID);
  glVertexAttribPointer(colorID, 4, GL_FLOAT, GL_FALSE, 0,
                        BUFFER_OFFSET(numVertices * 3 * sizeof(GLfloat)));
}
}; // namespace Engine::Renderer

void display(float delta, float x, float y, float z, float y_rot,
             float scale_fac) {
  rotate_y += fmodf(y_rot * delta, 360.0f);
  move_x += x * delta;
  move_y += y * delta;
  move_z += z * delta;
  scale += scale_fac * delta;
  glEnable(GL_DEPTH_TEST);
  glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glUseProgram(shaderProgramID);
  glBindVertexArray(vao);

  int model_loc = glGetUniformLocation(shaderProgramID, "model");
  int view_loc = glGetUniformLocation(shaderProgramID, "view");
  int proj_loc = glGetUniformLocation(shaderProgramID, "proj");
  glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 10.0f, 0.0f),  // camera position
                               glm::vec3(0.0f, 0.0f, 0.0f),   // target
                               glm::vec3(0.0f, 0.0f, -1.0f)); // up direction
  glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)width / height,
                                    0.1f, 100.0f);
  glm::mat4 model = glm::mat4(1.0f);
  model = glm::scale(model, glm::vec3(scale, scale, scale));
  model = glm::translate(model, glm::vec3(move_x, move_y, move_z));
  model =
      glm::rotate(model, glm::radians(rotate_y), glm::vec3(0.0f, 1.0f, 0.0f));

  glUniformMatrix4fv(proj_loc, 1, GL_FALSE, glm::value_ptr(proj));
  glUniformMatrix4fv(view_loc, 1, GL_FALSE, glm::value_ptr(view));
  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(model));

  glDrawArrays(GL_TRIANGLES, 0, mesh_data.mPointCount);
}

void init() {
  shaderProgramID = Engine::Renderer::Core::CompileShaders();
  Engine::Renderer::Core::generateObjectBufferMesh();
}

int main(int argc, char *argv[]) {
  // Unused parameter suppression for SDL main compatibility
  (void)argc;
  (void)argv;

  // Initialize SDL Video subsystem
  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError()
              << std::endl;
    return -1;
  }

  // Request OpenGL 4.1 Core Profile (Highest supported native macOS profile)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

  // Create Window with OpenGL Support
  SDL_Window *window = SDL_CreateWindow(
      "CG", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height,
      SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);

  if (!window) {
    std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError()
              << std::endl;
    SDL_Quit();
    return -1;
  }

  // Create OpenGL Context bound to the window
  SDL_GLContext glContext = SDL_GL_CreateContext(window);
  if (!glContext) {
    std::cerr << "OpenGL context could not be created! SDL_Error: "
              << SDL_GetError() << std::endl;
    SDL_DestroyWindow(window);
    SDL_Quit();
    return -1;
  }

  // Initialize GLEW (Must happen AFTER context creation)
  glewExperimental = GL_TRUE;
  GLenum err = glewInit();
  if (err != GLEW_OK) {
    std::cerr << "Error initializing GLEW: " << glewGetErrorString(err)
              << std::endl;
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return -1;
  }

  // Print Diagnostics
  std::cout << "OpenGL Vendor:   " << glGetString(GL_VENDOR) << std::endl;
  std::cout << "OpenGL Renderer: " << glGetString(GL_RENDERER) << std::endl;
  std::cout << "OpenGL Version:  " << glGetString(GL_VERSION) << std::endl;
  std::cout << "GLSL Version:    " << glGetString(GL_SHADING_LANGUAGE_VERSION)
            << std::endl;

  // Main Loop Flag & Event Handler
  bool quit = false;
  SDL_Event e;

  init();
  glClearColor(0.1f, 0.1f, 0.15f, 1.0f);

  float lastTime = (float)SDL_GetTicks() / 1000.0f;
  while (!quit) {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float y_rot = 0.0f;
    float scale_fac = 0.0f;
    while (SDL_PollEvent(&e) != 0) {
      if (e.type == SDL_QUIT ||
          (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) {
        quit = true;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_a)) {
        x = -100.0f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_d)) {
        x = 100.0f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_w)) {
        z = -100.0f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_s)) {
        z = 100.0f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_q)) {
        y = 100.0f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_e)) {
        y = -100.0f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_RIGHT)) {
        y_rot = 10000.0f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_LEFT)) {
        y_rot = -10000.0f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_EQUALS)) {
        scale_fac = 0.1f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_MINUS)) {
        scale_fac = -0.1f;
      }
      if ((e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_r)) {
        scale = 1.0f;
      }
    }
    float now = (float)SDL_GetTicks() / 1000.0f;
    float delta = now - lastTime;
    lastTime = now;

    display(delta, x, y, z, y_rot, scale_fac);

    // Swap Window buffers
    SDL_GL_SwapWindow(window);
  }

  // Cleanup resources cleanly
  SDL_GL_DeleteContext(glContext);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return 0;
}
