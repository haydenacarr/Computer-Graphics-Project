#define GL_SILENCE_DEPRECATION
#define WIDTH 800
#define HEIGHT 600

#include <GL/glew.h>
#include <SDL2/SDL.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <print>
#include <string>
#include <vector>

#include "data_structures.h"
#include "model.h"

#define BUFFER_OFFSET(i) ((void *)(i))

// MESH NAMES FOR RENDERING
// #define MESH_NAME "../assets/monkeyhead_smooth.dae"
#define HAND_NAME "../assets/main_model/model.dae"
// #define MESH_NAME "../assets/puppet_rigged_with_mixamo/scene.gltf"
//  #define MESH_NAME "../assets/backpack/backpack.obj"
#define HOUSE_NAME "../assets/a_house_3d_model_free/scene.gltf"
#define TERRAIN_NAME "../assets/terrain/terrain.obj"
#define ROPE_NAME "../assets/rope/rope2.obj"

#define MAX_BONE_INFLUENCE 4

GLuint shaderProgramID;
Model *object = nullptr;
Model *house = nullptr;
Model *terrain = nullptr;
Model *rope = nullptr;
std::vector<Model *> scene = {};
GLfloat rotate_y = 0.0f;
GLfloat swing = 0.0f;
GLfloat move_x = 0.0f;
GLfloat move_y = 0.0f;
GLfloat move_z = 0.0f;
GLfloat scale = 1.0f;
GLfloat spin = 0.0f;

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

float horizontalAngle = 3.14f;
float verticalAngle = 0.0f;
float mouseSpeed = 0.002f;

glm::vec3 cameraPos(0.0f, 0.0f, 10.0f);
glm::vec3 cameraDirection(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);
float cameraSpeed = 5.0f;

void display(float delta) {
  glEnable(GL_DEPTH_TEST);
  glClearColor(0.0f, 0.0f, 0.25f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glUseProgram(shaderProgramID);

  int model_loc = glGetUniformLocation(shaderProgramID, "model");
  int view_loc = glGetUniformLocation(shaderProgramID, "view");
  int proj_loc = glGetUniformLocation(shaderProgramID, "proj");
  glm::mat4 view =
      glm::lookAt(cameraPos, cameraPos + cameraDirection, cameraUp);
  glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)WIDTH / HEIGHT,
                                    0.1f, 100.0f);

  // root of the hierarchy
  glm::mat4 local1 = glm::mat4(1.0f);
  local1 = glm::scale(local1, glm::vec3(scale, scale, scale));
  local1 = glm::translate(local1, glm::vec3(object->xyz[0] + move_x,
                                            object->xyz[1] + move_y,
                                            object->xyz[2] + move_z));
  local1 =
      glm::rotate(local1, glm::radians(rotate_y), glm::vec3(0.0f, 1.0f, 0.0f));

  glm::mat4 global1 = local1;

  glUniformMatrix4fv(proj_loc, 1, GL_FALSE, glm::value_ptr(proj));
  glUniformMatrix4fv(view_loc, 1, GL_FALSE, glm::value_ptr(view));
  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(global1));
  object->Draw(shaderProgramID);

  // child of the hand
  glm::mat4 local2 = glm::translate(
      glm::mat4(1.0f), glm::vec3(rope->xyz[0], rope->xyz[1], rope->xyz[2]));
  swing += delta;
  float angle = 15.0f * sinf(swing * 2.0f);
  local2 =
      glm::rotate(local2, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f));
  glm::mat4 global2 = global1 * local2;
  glm::mat4 ropeDraw = glm::scale(global2, glm::vec3(0.15f));
  ropeDraw = glm::translate(ropeDraw, glm::vec3(0.0f, -5.0f, 0.0f));
  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(ropeDraw));
  rope->Draw(shaderProgramID);

  // child of the rope
  glm::mat4 local3 = glm::mat4(1.0f);
  local3 = glm::translate(
      local3, glm::vec3(house->xyz[0], house->xyz[1], house->xyz[2]));
  spin += 45.0f * delta;
  local3 = glm::rotate(local3, glm::radians(spin), glm::vec3(0.0f, 1.0f, 0.0f));

  glm::mat4 global3 = global2 * local3;
  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(global3));
  house->Draw(shaderProgramID);

  // terrain
  glm::mat4 global4 = glm::mat4(1.0f);
  global4 = glm::translate(
      global4, glm::vec3(terrain->xyz[0], terrain->xyz[1], terrain->xyz[2]));
  global4 = glm::scale(global4, glm::vec3(0.001f));
  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(global4));
  terrain->Draw(shaderProgramID);
}

void init() {
  shaderProgramID = Engine::Renderer::Core::CompileShaders();
  object = new Model(HAND_NAME, 0.0f, 0.0f, 0.0f);
  house = new Model(HOUSE_NAME, 0.0f, -0.8f, 0.0f);
  rope = new Model(ROPE_NAME, 0.0f, -0.2f, 0.08f);
  terrain = new Model(TERRAIN_NAME, 1.0f, 0.0f, 0.0f);
}

void mouseView(int xrel, int yrel) {
  horizontalAngle -= mouseSpeed * xrel;
  verticalAngle -= mouseSpeed * yrel;

  // stop the camera flipping over at the poles
  const float limit = glm::radians(89.0f);
  verticalAngle = glm::clamp(verticalAngle, -limit, limit);

  cameraDirection =
      glm::vec3(cos(verticalAngle) * sin(horizontalAngle), sin(verticalAngle),
                cos(verticalAngle) * cos(horizontalAngle));

  glm::vec3 right = glm::vec3(sin(horizontalAngle - 3.14f / 2.0f), 0,
                              cos(horizontalAngle - 3.14f / 2.0f));

  cameraUp = glm::cross(right, cameraDirection);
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
      "CG", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT,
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
  SDL_SetRelativeMouseMode(SDL_TRUE);

  // Print Diagnostics
  std::cout << "OpenGL Vendor:   " << glGetString(GL_VENDOR) << std::endl;
  std::cout << "OpenGL Renderer: " << glGetString(GL_RENDERER) << std::endl;
  std::cout << "OpenGL Version:  " << glGetString(GL_VERSION) << std::endl;
  std::cout << "GLSL Version:    " << glGetString(GL_SHADING_LANGUAGE_VERSION)
            << std::endl;

  // Main Loop Flag & Event Handler
  bool quit = false;
  SDL_Event e;

  std::println("C++ Version: 26");
  init();
  scene.push_back(object);
  scene.push_back(house);
  scene.push_back(rope);
  scene.push_back(terrain);

  glClearColor(0.0f, 0.0f, 0.5f, 1.0f);

  float lastTime = (float)SDL_GetTicks() / 1000.0f;

  while (!quit) {
    float now = (float)SDL_GetTicks() / 1000.0f;
    float delta = now - lastTime;
    lastTime = now;
    while (SDL_PollEvent(&e) != 0) {
      if (e.type == SDL_QUIT ||
          (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) {
        quit = true;
      }
      if (e.type == SDL_MOUSEMOTION) {
        mouseView(e.motion.xrel, e.motion.yrel);
      }
    }

    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    glm::vec3 camRight = glm::normalize(glm::cross(cameraDirection, cameraUp));
    if (keys[SDL_SCANCODE_W])
      cameraPos += cameraDirection * cameraSpeed * delta;
    if (keys[SDL_SCANCODE_S])
      cameraPos -= cameraDirection * cameraSpeed * delta;
    if (keys[SDL_SCANCODE_A])
      cameraPos -= camRight * cameraSpeed * delta;
    if (keys[SDL_SCANCODE_D])
      cameraPos += camRight * cameraSpeed * delta;
    if (keys[SDL_SCANCODE_Q])
      cameraPos += cameraUp * cameraSpeed * delta;
    if (keys[SDL_SCANCODE_E])
      cameraPos -= cameraUp * cameraSpeed * delta;
    if (keys[SDL_SCANCODE_H])
      move_x -= cameraSpeed * delta;
    if (keys[SDL_SCANCODE_K])
      move_x += cameraSpeed * delta;
    if (keys[SDL_SCANCODE_U])
      move_y -= cameraSpeed * delta;
    if (keys[SDL_SCANCODE_J])
      move_y += cameraSpeed * delta;
    if (keys[SDL_SCANCODE_Y])
      move_z -= cameraSpeed * delta;
    if (keys[SDL_SCANCODE_I])
      move_z += cameraSpeed * delta;
    if (keys[SDL_SCANCODE_RIGHT])
      rotate_y += fmodf(50.0f * delta, 360.0f);
    if (keys[SDL_SCANCODE_LEFT])
      rotate_y -= fmodf(50.0f * delta, 360.0f);
    if (keys[SDL_SCANCODE_MINUS])
      scale -= 0.8f * delta;
    if (keys[SDL_SCANCODE_EQUALS])
      scale += 0.8f * delta;
    if (keys[SDL_SCANCODE_R])
      scale = 1.0f;

    display(delta);

    // Swap Window buffers
    SDL_GL_SwapWindow(window);
  }

  // Cleanup resources cleanly
  delete object;
  delete house;
  delete terrain;
  delete rope;
  SDL_GL_DeleteContext(glContext);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
