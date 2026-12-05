#pragma once

#include "CharData.h"

typedef void* GlyphPtr;

class FreeTypeInternal;

class FreeTypeFont
{
public:
	FreeTypeFont(const std::string& faceName, int fontSize);
	~FreeTypeFont();

	std::unique_ptr<CharData> LoadGlyphData(char32_t character, bool& anyColourGlyphs);

	int CalcKern(int firstChar, int secondChar);

	int GetLineAscent();
	int GetLineDescent();

protected:
	GlyphPtr FindGlyph(char32_t character);

private:
	std::unique_ptr<FreeTypeInternal> m_internal;
};
