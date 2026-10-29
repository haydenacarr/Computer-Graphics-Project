#version 330

in vec3 LightIntensity;
in vec2 Texture;
out vec4 frag_colour;

uniform sampler2D texture_diffuse1;

void main(){
	frag_colour = vec4(LightIntensity * texture(texture_diffuse1, Texture).rgb, 1.0);
}