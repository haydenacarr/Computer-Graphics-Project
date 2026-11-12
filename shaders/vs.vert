#version 330

layout(location = 0) in vec3 vertex_position;
layout(location = 1) in vec3 vertex_normal;
layout(location = 2) in vec2 vertex_texture;

out vec3 LightIntensity;
out vec2 Texture;
out vec3 vNormal;
out vec3 vPosition;

vec3 LightDirection = normalize(vec3(-1.0, -1.0, -0.5));
vec3 Kd = vec3 (1.0, 1.0, 1.0); // white diffuse surface reflectance
vec3 Ld = vec3 (1.0, 1.0, 1.0); // Light source intensity
vec3 Ka = vec3(0.2, 0.2, 0.2); // Ambient reflectance
vec3 La = vec3(1.0, 1.0, 1.0); // Intensity

uniform mat4 view;
uniform mat4 proj;
uniform mat4 model;

void main(){

  mat4 ModelViewMatrix = view * model;
  mat3 NormalMatrix =  mat3(ModelViewMatrix);
  // Convert normal and position to eye coords
  // Normal in view space
  vec3 tnorm = normalize( NormalMatrix * vertex_normal);
  //normalised vector towards the light source
  vec3 s = normalize(mat3(view) * -LightDirection);

  //calculate ambient light by using ambient reflectance and ambient intensity
  vec3 ambient = La * Ka;
  //calculate diffuse lighting based on the surface angle to the light.
  vec3 diffuse = Ld * Kd * max(dot(s, tnorm), 0.0);

  // The diffuse shading equation, dot product gives us the cosine of angle between the vectors
  LightIntensity = ambient + diffuse;

  Texture = vertex_texture;
  vNormal = vertex_normal;
  vPosition = vertex_position;

  // Convert position to clip coordinates and pass along
  gl_Position = proj * view * model * vec4(vertex_position,1.0);
}