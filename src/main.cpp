#define GL_SILENCE_DEPRECATION
#define WIDTH 800
#define HEIGHT 600

#include <GL/glew.h>
#include <SDL2/SDL.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/noise.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <print>
#include <string>
#include <vector>

#include "data_structures.h"
#include "model.h"
#include "terrain.h"

#define BUFFER_OFFSET(i) ((void *)(i))

// MESH NAMES FOR RENDERING
// #define MESH_NAME "../assets/monkeyhead_smooth.dae"
#define HAND_NAME "../assets/main_model/model.dae"
// #define MESH_NAME "../assets/puppet_rigged_with_mixamo/scene.gltf"
// #define MESH_NAME "../assets/backpack/backpack.obj"
#define HOUSE_NAME "../assets/a_house_3d_model_free/scene.gltf"
// #define TERRAIN_NAME "../assets/terrain/terrain.obj"
#define ROPE_NAME "../assets/rope/rope2.obj"
#define DOLL_NAME "../assets/wooden_doll_low_poly/scene.gltf"

#define MAX_BONE_INFLUENCE 4

// GLobal vars
GLuint shaderProgramID;
Model *object = nullptr;
Model *house = nullptr;
Model *rope = nullptr;
Mesh *terrain = nullptr;
Model *doll = nullptr;
std::vector<Model *> scene = {};
GLfloat rotate_y = 0.0f;
GLfloat swing = 0.0f;
GLfloat move_x = 0.0f;
GLfloat move_y = 0.0f;
GLfloat move_z = 0.0f;
GLfloat scale = 1.0f;
GLfloat spin = 0.0f;
float ropeHeight = 1.0f;
float ropeMidY = 0.0f;
glm::vec3 dollHead(0.0f, 1.0f, 0.0f);


float horizontalAngle = 3.14f;
float verticalAngle = 0.0f;
float mouseSpeed = 0.002f;

glm::vec3 cameraPos(0.0f, 0.0f, 20.0f);
glm::vec3 cameraDirection(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp(0.0f, 5.0f, 0.0f);
float cameraSpeed = 5.0f;

namespace Engine::Core {

// Read the shader source code from a file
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

// Add a shader to the program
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

// Compile and link the shaders into a program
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
}; // namespace Engine::Core

namespace Engine::Renderer {
// Initialise the renderer
void init() {
  shaderProgramID = Engine::Core::CompileShaders();
  object = new Model(HAND_NAME, 0.0f, 1.3f, 0.0f);
  house = new Model(HOUSE_NAME, -3.2f, 0.0f, 0.0f);
  rope = new Model(ROPE_NAME, 0.0f, 0.0f, 0.0f);
  doll = new Model(DOLL_NAME, 0.0f, 0.0f, 0.0f);
  dollHead = doll->meshes[0].vertices[0].Position;
  for (const auto &m : doll->meshes)
    for (const auto &v : m.vertices)
      if (v.Position.y > dollHead.y) dollHead = v.Position;

  // Place the doll so its head sits directly under fingerMid (x = 0, z = 0.28)
  doll->xyz[0] = -dollHead.x * 0.32f;
  doll->xyz[1] = -dollHead.y * 0.32f - 0.5f;
  doll->xyz[2] = -dollHead.z * 0.32f + 0.28f;

  float minY = 1e9f, maxY = -1e9f;
  for (const auto &m : rope->meshes) {
    for (const auto &v : m.vertices) {
      minY = std::min(minY, v.Position.y);
      maxY = std::max(maxY, v.Position.y);
    }
  }
  if (maxY > minY) {
    ropeHeight = maxY - minY;
    ropeMidY = 0.5f * (minY + maxY);
  }
  
  terrain = Engine::Renderer::Terrain::createProceduralTerrain();
  terrain->shellCount = 24;
  terrain->shellHeight = 0.25f;
}

//Draw the rope between two points
void drawRope(int model_loc, const glm::vec3 &top, const glm::vec3 &bottom) {
  glm::vec3 diff = bottom - top;
  float len = glm::length(diff);

  glm::vec3 dir = diff / len;
  glm::vec3 axis = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), dir);
  float cosT = glm::clamp(dir.y, -1.0f, 1.0f);

  glm::mat4 rot =
      (glm::length(axis) > 1e-4f)
          ? glm::rotate(glm::mat4(1.0f), acosf(cosT), glm::normalize(axis))
          : (cosT < 0.0f ? glm::rotate(glm::mat4(1.0f), glm::radians(180.0f),
                                       glm::vec3(1.0f, 0.0f, 0.0f))
                         : glm::mat4(1.0f));

  glm::mat4 m =
      glm::translate(glm::mat4(1.0f), (top + bottom) * 0.5f) * rot *
      glm::scale(glm::mat4(1.0f), glm::vec3(0.05f, len / ropeHeight, 0.05f)) *
      glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -ropeMidY, 0.0f));
  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(m));
  rope->Draw(shaderProgramID);
}

// Render the scene
void display(float delta) {
  glEnable(GL_DEPTH_TEST);
  glClearColor(0.0f, 0.1f, 0.25f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glUseProgram(shaderProgramID);

  int model_loc = glGetUniformLocation(shaderProgramID, "model");
  int view_loc = glGetUniformLocation(shaderProgramID, "view");
  int proj_loc = glGetUniformLocation(shaderProgramID, "proj");
  int viewPos_loc = glGetUniformLocation(shaderProgramID, "viewPos");

  glm::mat4 view =
      glm::lookAt(cameraPos, cameraPos + cameraDirection, cameraUp);
  glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)WIDTH / HEIGHT,
                                    0.1f, 100.0f);

  glUniformMatrix4fv(proj_loc, 1, GL_FALSE, glm::value_ptr(proj));
  glUniformMatrix4fv(view_loc, 1, GL_FALSE, glm::value_ptr(view));
  glUniform3fv(viewPos_loc, 1, glm::value_ptr(cameraPos));

  // Root of the hierarchy
  glm::mat4 local1 = glm::mat4(1.0f);
  local1 = glm::scale(local1, glm::vec3(scale * 3.5f));
  local1 = glm::translate(local1, glm::vec3(object->xyz[0] + move_x,
                                            object->xyz[1] + move_y,
                                            object->xyz[2] + move_z));
  local1 =
      glm::rotate(local1, glm::radians(rotate_y), glm::vec3(0.0f, 1.0f, 0.0f));
  glm::mat4 global1 = local1;

  // Handle the animation of the objects
  swing += delta;
  float pullHouse = 0.5f + 0.5f * sinf(swing * 1.4f);
  float pullDoll = 0.5f + 0.5f * sinf(swing * 2.1f + 1.5f);
  float pullTerrain = 0.5f + 0.5f * sinf(swing * 1.1f + 3.0f);

  // Attatch each of the ropes to the hand
  glm::vec3 fingerLeft = glm::vec3(
      global1 * glm::vec4(-0.11f, -0.03f + pullHouse * 0.05f, 0.05f, 1.0f));
  glm::vec3 fingerMid = glm::vec3(
      global1 * glm::vec4(0.00f, -0.05f + pullDoll * 0.06f, 0.08f, 1.0f));
  glm::vec3 fingerRight = glm::vec3(
      global1 * glm::vec4(0.11f, -0.03f + pullTerrain * 0.05f, 0.05f, 1.0f));


  // Tilting house
  float houseGroundY =
      Engine::Renderer::Terrain::terrainHeight(house->xyz[0], house->xyz[2]) -
      3.5f;
  glm::mat4 global3 = glm::translate(
      glm::mat4(1.0f), glm::vec3(house->xyz[0], houseGroundY + pullHouse * 0.45f,
                                 house->xyz[2]));
  global3 = glm::rotate(global3, glm::radians(pullHouse * 22.0f),
                        glm::vec3(0.0f, 0.0f, 1.0f));
  global3 = glm::rotate(global3, glm::radians(pullHouse * 8.0f),
                        glm::vec3(1.0f, 0.0f, 0.0f));
  global3 = glm::scale(global3, glm::vec3(1.6f));
  glm::vec3 houseTarget =
      glm::vec3(global3 * glm::vec4(0.25f, 0.85f, 0.0f, 1.0f));

  // Marionette
  glm::mat4 global4 = glm::translate(
      glm::mat4(1.0f),
      glm::vec3(doll->xyz[0] + 0.35f * sinf(swing * 2.0f),
                doll->xyz[1] + pullDoll * 1.4f, doll->xyz[2]));
  global4 = glm::rotate(global4, glm::radians(14.0f * sinf(swing * 2.0f)),
                        glm::vec3(0.0f, 0.0f, 1.0f));
  global4 = glm::rotate(global4, glm::radians(sinf(swing * 1.5f) * 35.0f),
                        glm::vec3(0.0f, 1.0f, 0.0f));
  global4 = glm::scale(global4, glm::vec3(0.32f));
    glm::vec3 dollTarget =
      glm::vec3(global4 * glm::vec4(dollHead, 1.0f));

  // Terrain
  glm::mat4 global5 =
      glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -3.5f, 0.0f));
  float pullX = 3.5f;
  float pullZ = 0.5f;
  float groundY = Engine::Renderer::Terrain::terrainHeight(pullX, pullZ) - 3.5f;
  glm::vec3 terrainTarget(pullX, groundY + pullTerrain * 1.8f, pullZ);

  // Setup lights: directional moonlight + warm point light attached to tilting house
  glm::vec4 lightPos[2] = {
      glm::vec4(-0.4f, 1.0f, 0.3f, 0.0f),
      glm::vec4(glm::vec3(global3[3]) + glm::vec3(0.0f, 1.2f, 0.4f), 1.0f)};
  glm::vec3 lightColor[2] = {
      glm::vec3(0.6f, 0.65f, 0.8f),
      glm::vec3(1.0f, 0.65f, 0.25f)};

  glUniform4fv(glGetUniformLocation(shaderProgramID, "lightPos"), 2,
               glm::value_ptr(lightPos[0]));
  glUniform3fv(glGetUniformLocation(shaderProgramID, "lightColor"), 2,
               glm::value_ptr(lightColor[0]));

  // Draw objects in the scene
  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(global1));
  object->Draw(shaderProgramID);

  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(global3));
  house->Draw(shaderProgramID);

  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(global4));
  doll->Draw(shaderProgramID);

  // Deform and draw terrain
  glUniform2f(glGetUniformLocation(shaderProgramID, "terrainPullXZ"), pullX,
              pullZ);
  glUniform1f(glGetUniformLocation(shaderProgramID, "terrainPullHeight"),
              pullTerrain * 1.8f);
  glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(global5));
  terrain->Draw(shaderProgramID);
  glUniform1f(glGetUniformLocation(shaderProgramID, "terrainPullHeight"), 0.0f);

  // Draw the ropes connecting to each object
  drawRope(model_loc, fingerLeft, houseTarget);
  drawRope(model_loc, fingerMid, dollTarget);
  drawRope(model_loc, fingerRight, terrainTarget);
}
}; // namespace Engine::Renderer

namespace Engine::Controls {
// Handle mouse movement for camera view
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

// Handle input for movement
void keyboardInput(float delta) {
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
}
}; // namespace Engine::Controls

int main(int argc, char *argv[]) {
  // Unused parameter suppression for SDL main compatibility
  (void)argc;
  (void)argv;

  // Initialise SDL Video subsystem
  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError()
              << std::endl;
    return -1;
  }

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

  // Create Window
  SDL_Window *window = SDL_CreateWindow(
      "CG", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT,
      SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);

  if (!window) {
    std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError()
              << std::endl;
    SDL_Quit();
    return -1;
  }

  // Bind OpenGL context to the window 
  SDL_GLContext glContext = SDL_GL_CreateContext(window);
  if (!glContext) {
    std::cerr << "OpenGL context could not be created! SDL_Error: "
              << SDL_GetError() << std::endl;
    SDL_DestroyWindow(window);
    SDL_Quit();
    return -1;
  }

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

  std::cout << "OpenGL Vendor:   " << glGetString(GL_VENDOR) << std::endl;
  std::cout << "OpenGL Renderer: " << glGetString(GL_RENDERER) << std::endl;
  std::cout << "OpenGL Version:  " << glGetString(GL_VERSION) << std::endl;
  std::cout << "GLSL Version:    " << glGetString(GL_SHADING_LANGUAGE_VERSION)
            << std::endl;

  // Main Loop Flag & Event Handler
  bool quit = false;
  SDL_Event e;

  std::println("C++ Version: 26");
  Engine::Renderer::init();
  scene.push_back(object);
  scene.push_back(house);
  scene.push_back(rope);
  scene.push_back(doll);

  glClearColor(0.0f, 0.0f, 1.0f, 1.0f);

  float lastTime = (float)SDL_GetTicks() / 1000.0f;

  // main loop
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
        Engine::Controls::mouseView(e.motion.xrel, e.motion.yrel);
      }
    }

    Engine::Controls::keyboardInput(delta);

    Engine::Renderer::display(delta);

    // Swap Window buffers
    SDL_GL_SwapWindow(window);
  }

  delete object;
  delete house;
  delete terrain;
  delete rope;
  delete doll;
  SDL_GL_DeleteContext(glContext);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
