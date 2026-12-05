#version 330 core

in vec2 vertexAttrib;
in vec2 textureAttrib;

// instance inputs
in vec2 pos, size;
in uvec2 textorg, textoff;

out vec2 TexCoordsPassed;
flat out int background;

uniform mat4 projection;
uniform uint texWidth;
uniform uint texHeight;

void main()
{
    gl_Position = projection * vec4(pos + vertexAttrib * size, 0.0, 1.0);
    TexCoordsPassed = (textorg + textureAttrib * textoff) / vec2(texWidth, texHeight);
	background = (gl_InstanceID == 0) ? 1 : 0;
}
