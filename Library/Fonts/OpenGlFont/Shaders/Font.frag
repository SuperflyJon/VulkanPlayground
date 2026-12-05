#version 330 core

in vec2 TexCoordsPassed;
flat in int background;

out vec4 colour;

uniform sampler2D text;
uniform vec3 textColour;

void main()
{
	colour = vec4((background == 1) ? vec3(0.25) : textColour, texture(text, TexCoordsPassed).r);
}
