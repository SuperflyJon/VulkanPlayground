#pragma once

#include <string>
#include <vector>

#pragma warning (disable:4201)
#include <glm/glm.hpp>

#define UNSET_UINT ((unsigned int)(-1))

class BitmapFont;

struct Attrib
{
	const char* name;
	int numDataPoints;
	unsigned int type;
	bool instanced;
};

#include "D:\Code\repos\Vulkan\VulkanPlayground\Library\Fonts\FontData.h"

struct FontVertixStruct
{
	glm::vec2 pos;
	glm::vec2 size;
	unsigned short textorgX, textorgY;
	unsigned short textoffX, textoffY;
};

class OpenGL2DFont : public FontData
{
public:
	OpenGL2DFont(const std::string& faceName = "Arial", int fontSize = 24, unsigned int width = 0, unsigned int height = 0)
		: initialWidth(width), initialHeight(height), fontProgram(0), fontVAO(0), fontInstVBO(0), fontTexture(UNSET_UINT), FontData(faceName, fontSize)
	{
	}

	int index = 0;

	void RecordCharacter(char32_t character, float x, float y, const glm::vec3& colour, float scale) override;
	void SetupBackdrop(size_t x, size_t y, size_t backdropWidth, size_t backdropHeight, const glm::vec3& backgroundColour) override;

	void RenderText(bool recreateFont);

private:
	unsigned int fontProgram;
	unsigned int fontVAO;
	unsigned int fontInstVBO;

	static const int MAX_STR_LEN = 100;
	FontVertixStruct fontInstVertices[MAX_STR_LEN];
	mutable std::u32string oldText;
	unsigned int initialWidth, initialHeight;

	unsigned int fontTexture;

	glm::vec3 singleColour;	// Just a single colour for sample
};
