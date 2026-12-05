#include "pch.h"
#include "OGLFontRenderer.h"
#include <GL/glew.h>
#include "D:\Code\repos\Vulkan\VulkanPlayground\Library\Fonts\CharData.h"

#include "Program.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

std::vector<Attrib> fontAttribs = {
	{ "vertexAttrib",	2 , GL_FLOAT, false },
	{ "textureAttrib",	2 , GL_FLOAT, false },
	{ "pos",	2 , GL_FLOAT, true },
	{ "size",	2 , GL_FLOAT, true },
	{ "textorg",	2 , GL_UNSIGNED_SHORT, true },
	{ "textoff",	2 , GL_UNSIGNED_SHORT, true }
};

std::vector<GLfloat> fontVertices = {
	0.0f,	1.0f,	0.0f, 1.0f,
	0.0f,	0.0f,	0.0f, 0.0f,
	1.0f,	0.0f,	1.0f, 0.0f,

	0.0f,	1.0f,	0.0f, 1.0f,
	1.0f,	0.0f,	1.0f, 0.0f,
	1.0f,	1.0f,	1.0f, 1.0f
};

void SizeChanged(unsigned int width, unsigned int height)
{
	glm::mat4 projection = glm::ortho(0.0f, (float)width, 0.0f, (float)height);
	glUniformMatrix4fv(0, 1, GL_FALSE, glm::value_ptr(projection));
}

void OpenGL2DFont::RecordCharacter(char32_t character, float x, float y, const glm::vec3& colour, float scale)
{
	const CharData& charData = GetChar(character);
	auto &fontDetails = fontInstVertices[index];
	// Set position of glyph / texture co-ords
	fontDetails.pos = glm::vec2(x, y + ( (int)charData.Bitmap_top()) * scale);
	fontDetails.size = glm::vec2(charData.Width() * scale, -(float)(charData.Rows() * scale));
	fontDetails.textorgX = (short)charData.OffsetX(), fontDetails.textorgY = (short)charData.OffsetY();
	fontDetails.textoffX = (short)charData.Width(), fontDetails.textoffY = (short)charData.Rows();
	index++;
	singleColour = colour;
}

void OpenGL2DFont::SetupBackdrop(size_t x, size_t y, size_t backdropWidth, size_t backdropHeight, const glm::vec3& backgroundColour)
{
	index = 0;

	const CharData& charData = GetChar('.');
	auto& fontDetails = fontInstVertices[index];
	fontDetails.pos = glm::vec2((float)x, (float)y);
	fontDetails.size = glm::vec2(backdropWidth, backdropHeight);
	fontDetails.textorgX = (short)charData.OffsetX() + (short)(charData.Width() + 1) / 2, fontDetails.textorgY = (short)charData.OffsetY();
	fontDetails.textoffX = 1, fontDetails.textoffY = 1;
	index++;
}

void OpenGL2DFont::RenderText(bool recreateFont)
{
	if (fontProgram == 0)
	{
		if (!glCreateShader)
			glewInit();

		fontProgram = CreateProgramWithGeometryShader("Font", "", "Font", fontAttribs);
		glUseProgram(fontProgram);

		// First 2 attributes are vertex + texutre
		const int NUM_MAIN_ATTRIBUTES = 2;
		fontVAO = CreateBufferFloatArray(fontProgram, fontAttribs, fontVertices, false, 0, NUM_MAIN_ATTRIBUTES);
		// Instance attributes - skip first 2
		fontInstVBO = CreateVBO(fontVAO, fontProgram, fontAttribs, nullptr, sizeof(fontInstVertices), NUM_MAIN_ATTRIBUTES, 0);

		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);	// Probably need to set this in the drawing function in case it's changed...

		SizeChanged(initialWidth, initialHeight);
	}

	if (fontTexture == UNSET_UINT || recreateFont)
	{
		glGenTextures(1, &fontTexture);
		glBindTexture(GL_TEXTURE_2D, fontTexture);

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, (GLsizei)bitmapWidth, (GLsizei)bitmapHeight, 0, GL_RED, GL_UNSIGNED_BYTE, bitmapData.get());

		// Set texture options
		float color[] = { 0.0f, 0.0f, 0.0f, 1.0f };	// This is the default anyway
		glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, color);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);	// Linear for scaled fonts
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}

	glUniform3f(3, singleColour.x, singleColour.y, singleColour.z);
	glBindBuffer(GL_ARRAY_BUFFER, fontInstVBO);

	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(FontVertixStruct) * index, fontInstVertices); // Be sure to use glBufferSubData and not glBufferData

	glBindVertexArray(fontVAO);

	glUniform1ui(1, (GLuint)bitmapWidth);
	glUniform1ui(2, (GLuint)bitmapHeight);

	glActiveTexture(GL_TEXTURE0 + 0);
	glBindTexture(GL_TEXTURE_2D, fontTexture);

	// Disable depth test and enable blending if not already in the right state, then reset to previous state after drawing
	bool depthEnabled = (glIsEnabled(GL_DEPTH_TEST) == GL_TRUE);
	bool blendEnabled = (glIsEnabled(GL_BLEND) == GL_TRUE);
	if (depthEnabled)
		glDisable(GL_DEPTH_TEST);
	if (!blendEnabled)
		glEnable(GL_BLEND);

	glUniform3f(3, singleColour.x, singleColour.y, singleColour.z);
	glDrawArraysInstanced(GL_TRIANGLES, 0, 6, (GLsizei)index);

	if (depthEnabled)
		glEnable(GL_DEPTH_TEST);
	if (!blendEnabled)
		glDisable(GL_BLEND);
}
