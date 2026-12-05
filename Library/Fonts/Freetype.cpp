#include "pch.h"
#include "Freetype.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <array>
#include <dwrite_2.h>
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <wrl/client.h>
#include "Utils/FileUtil.h"
#include "Utils/StrUtil.h"
#include "Utils/WinUtil.h"

#pragma comment(lib, "dwrite.lib")

using Microsoft::WRL::ComPtr;

constexpr char32_t TofuChar = 0x000025A1;	// Tofu unfound character
constexpr char32_t UnicodeReplacementChar = 0xFFFD;	// Replacement character for invalid unicode sequences

std::string GetUnicodeOutput(char32_t character)
{
	std::ostringstream oss;
	oss << "U+" << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << (uint32_t)character;
	return oss.str();
}

class FreetypeDelayed : public FileUtils::DelayedLib
{
public:
	FreetypeDelayed() : FileUtils::DelayedLib("freetype.dll") {}

	typedef FT_Error(*FT_Init_FreeTypeFP)(FT_Library* alibrary);
	typedef FT_Error(*FT_New_FaceFP)(FT_Library library, const char* filepathname, FT_Long face_index, FT_Face* aface);
	typedef FT_Error(*FT_Set_Pixel_SizesFP)(FT_Face face, FT_UInt pixel_width, FT_UInt pixel_height);
	typedef FT_Error(*FT_Load_GlyphFP)(FT_Face face, FT_ULong char_code, FT_Int32 load_flags);
	typedef FT_Error(*FT_Done_FaceFP)(FT_Face face);
	typedef FT_Error(*FT_Done_FreeTypeFP)(FT_Library library);

	typedef FT_Error(*FT_Select_CharmapFP)(FT_Face face, FT_Encoding encoding);
	typedef FT_Error(*FT_Select_SizeFP)(FT_Face face, FT_Int strike_index);
	typedef FT_UInt(*FT_Get_Char_IndexFP)(FT_Face face, FT_ULong charcode);
	typedef FT_Error(*FT_Get_KerningFP)(FT_Face face, FT_UInt left_glyph, FT_UInt right_glyph, FT_UInt kern_mode, FT_Vector* akerning);

	FT_Init_FreeTypeFP FT_Init_FreeType = nullptr;
	FT_New_FaceFP FT_New_Face = nullptr;
	FT_Set_Pixel_SizesFP FT_Set_Pixel_Sizes = nullptr;
	FT_Load_GlyphFP FT_Load_Glyph = nullptr;
	FT_Done_FreeTypeFP FT_Done_FreeType = nullptr;
	FT_Done_FaceFP FT_Done_Face = nullptr;
	FT_Select_CharmapFP FT_Select_Charmap = nullptr;
	FT_Select_SizeFP FT_Select_Size = nullptr;
	FT_Get_Char_IndexFP FT_Get_Char_Index = nullptr;
	FT_Get_KerningFP FT_Get_Kerning = nullptr;

protected:
	void FreetypeDelayed::Init()
	{
		LoadFunction(FT_Init_FreeType, "FT_Init_FreeType");
		LoadFunction(FT_New_Face, "FT_New_Face");
		LoadFunction(FT_Set_Pixel_Sizes, "FT_Set_Pixel_Sizes");
		LoadFunction(FT_Load_Glyph, "FT_Load_Glyph");
		LoadFunction(FT_Done_FreeType, "FT_Done_FreeType");
		LoadFunction(FT_Done_Face, "FT_Done_Face");
		LoadFunction(FT_Select_Charmap, "FT_Select_Charmap");
		LoadFunction(FT_Select_Size, "FT_Load_Glyph");
		LoadFunction(FT_Get_Char_Index, "FT_Get_Char_Index");
		LoadFunction(FT_Get_Kerning, "FT_Get_Kerning");
	}
};

FreetypeDelayed& GetFtLib()
{
	// Single instance to avoid re-loading freetype
	static FreetypeDelayed ftDll;
	return ftDll;
}

class FTI_Font
{
public:
	FTI_Font(FT_Library ftLib, const std::string& fontName, FT_Long faceIndex, int fontSize)
	{
		if (GetFtLib().FT_New_Face(ftLib, fontName.c_str(), faceIndex, &face))
			throw std::runtime_error("ERROR::FREETYPE: Failed to load font");

		// Fixed sized fonts are no longer used but just in case
		if (FT_HAS_FIXED_SIZES(face))
		{
			int best_match = 0;
			int diff = INT_MAX;
			for (int i = 0; i < face->num_fixed_sizes; ++i)
			{
				int ndiff = std::abs(fontSize - (face->available_sizes[i].x_ppem / 64));
				if (ndiff < diff)
				{
					best_match = i;
					diff = ndiff;
				}
			}
			GetFtLib().FT_Select_Size(face, best_match);
		}
		else
			GetFtLib().FT_Set_Pixel_Sizes(face, 0, fontSize);
	}
	~FTI_Font()
	{
		GetFtLib().FT_Done_Face(face);
	}
	
	FT_GlyphSlot FindGlyph(char32_t character)
	{
		if (character == U'\t')
			character = ' ';	// Use space and times advance by 4

		// Load character glyph
		int index = GetFtLib().FT_Get_Char_Index(face, character);
		if (index == 0)
			return nullptr;

		//std::cout << "Loading character " << GetUnicodeOutput(character) << "\n";	// Debug output

		FT_Int32 loadFlags = FT_LOAD_RENDER;
		if (FT_HAS_COLOR(face))
			loadFlags |= FT_LOAD_COLOR;

		if (GetFtLib().FT_Load_Glyph(face, index, loadFlags))
			throw std::runtime_error("ERROR::FREETYTPE: Failed to load Glyph");

		return face->glyph;
	}

	int GetKerning(int firstGlyphIndex, int secondGlyphIndex)
	{
		FT_Vector kernAdvance;
		if (GetFtLib().FT_Get_Kerning(face, firstGlyphIndex, secondGlyphIndex, ft_kerning_unfitted, &kernAdvance) == 0)
			return kernAdvance.x;
		else
			return 0;
	}

	int GetLineAscent() { return face->size->metrics.ascender; }
	int GetLineDescent() { return face->size->metrics.descender; }

private:
	FT_Face face;
};

struct FontSource
{
	std::string fileName;
	FT_Long faceIndex = 0;

	bool operator<(const FontSource& other) const
	{
		int cmp = _stricmp(fileName.c_str(), other.fileName.c_str());
		if (cmp != 0)
			return cmp < 0;
		return faceIndex < other.faceIndex;
	}

	bool operator==(const FontSource& other) const
	{
		return StrUtils::CaselessCompare(fileName, other.fileName) && faceIndex == other.faceIndex;
	}
};

class DWriteTextAnalysisSource final : public IDWriteTextAnalysisSource
{
public:
	explicit DWriteTextAnalysisSource(std::wstring text) : m_text(std::move(text)) {}

	UINT32 Length() const { return static_cast<UINT32>(m_text.size()); }

	IFACEMETHOD(QueryInterface)(REFIID riid, void** ppvObject) override
	{
		if (!ppvObject)
			return E_POINTER;
		if (riid == __uuidof(IUnknown) || riid == __uuidof(IDWriteTextAnalysisSource))
		{
			*ppvObject = static_cast<IDWriteTextAnalysisSource*>(this);
			AddRef();
			return S_OK;
		}
		*ppvObject = nullptr;
		return E_NOINTERFACE;
	}

	IFACEMETHOD_(ULONG, AddRef)() override { return 1; }
	IFACEMETHOD_(ULONG, Release)() override { return 1; }

	IFACEMETHOD(GetTextAtPosition)(UINT32 textPosition, WCHAR const** textString, UINT32* textLength) override
	{
		if (textPosition >= m_text.size())
		{
			*textString = nullptr;
			*textLength = 0;
		}
		else
		{
			*textString = m_text.data() + textPosition;
			*textLength = static_cast<UINT32>(m_text.size() - textPosition);
		}
		return S_OK;
	}

	IFACEMETHOD(GetTextBeforePosition)(UINT32 textPosition, WCHAR const** textString, UINT32* textLength) override
	{
		if (textPosition == 0 || textPosition > m_text.size())
		{
			*textString = nullptr;
			*textLength = 0;
		}
		else
		{
			*textString = m_text.data();
			*textLength = textPosition;
		}
		return S_OK;
	}

	IFACEMETHOD_(DWRITE_READING_DIRECTION, GetParagraphReadingDirection)() override
	{
		return DWRITE_READING_DIRECTION_LEFT_TO_RIGHT;
	}

	IFACEMETHOD(GetLocaleName)(UINT32 textPosition, UINT32* textLength, WCHAR const** localeName) override
	{
		*textLength = (textPosition < m_text.size()) ? static_cast<UINT32>(m_text.size() - textPosition) : 0;
		*localeName = L"";
		return S_OK;
	}

	IFACEMETHOD(GetNumberSubstitution)(UINT32 textPosition, UINT32* textLength, IDWriteNumberSubstitution** numberSubstitution) override
	{
		*textLength = (textPosition < m_text.size()) ? static_cast<UINT32>(m_text.size() - textPosition) : 0;
		*numberSubstitution = nullptr;
		return S_OK;
	}

private:
	std::wstring m_text;
};

class DirectWriteFallback
{
public:
	DirectWriteFallback()
	{
		ComPtr<IDWriteFactory> factory;
		if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(factory.GetAddressOf()))))
			return;
		if (FAILED(factory.As(&m_factory)))
			return;
		if (FAILED(m_factory->GetSystemFontFallback(&m_fallback)))
			return;
		m_factory->GetSystemFontCollection(&m_fontCollection);
	}

	bool IsAvailable() const { return m_fallback != nullptr; }

	std::optional<FontSource> FindFont(const std::string& baseFaceName, char32_t character) const
	{
		if (!m_fallback)
			return std::nullopt;

		std::wstring utf16 = StrUtils::UTF32toUTF16({ character });
		if (utf16.empty())
			return std::nullopt;

		DWriteTextAnalysisSource source(std::move(utf16));
		std::wstring baseFamily = StrUtils::Widen(baseFaceName);

		UINT32 mappedLength = 0;
		ComPtr<IDWriteFont> mappedFont;
		FLOAT scale = 1.0f;
		HRESULT hr = m_fallback->MapCharacters(
			&source,
			0,
			source.Length(),
			m_fontCollection.Get(),
			baseFamily.empty() ? nullptr : baseFamily.c_str(),
			DWRITE_FONT_WEIGHT_NORMAL,
			DWRITE_FONT_STYLE_NORMAL,
			DWRITE_FONT_STRETCH_NORMAL,
			&mappedLength,
			&mappedFont,
			&scale);

		if (FAILED(hr) || !mappedFont || mappedLength == 0)
			return std::nullopt;

		ComPtr<IDWriteFontFace> fontFace;
		if (FAILED(mappedFont->CreateFontFace(&fontFace)))
			return std::nullopt;

		UINT32 fileCount = 0;
		if (FAILED(fontFace->GetFiles(&fileCount, nullptr)) || fileCount == 0)
			return std::nullopt;

		std::vector<IDWriteFontFile*> rawFiles(fileCount, nullptr);
		if (FAILED(fontFace->GetFiles(&fileCount, rawFiles.data())))
			return std::nullopt;

		ComPtr<IDWriteFontFile> fontFile;
		fontFile.Attach(rawFiles[0]);
		for (UINT32 i = 1; i < fileCount; ++i)
		{
			if (rawFiles[i])
				rawFiles[i]->Release();
		}

		const void* refKey = nullptr;
		UINT32 refKeySize = 0;
		if (FAILED(fontFile->GetReferenceKey(&refKey, &refKeySize)))
			return std::nullopt;

		ComPtr<IDWriteFontFileLoader> loader;
		if (FAILED(fontFile->GetLoader(&loader)))
			return std::nullopt;

		ComPtr<IDWriteLocalFontFileLoader> localLoader;
		if (FAILED(loader.As(&localLoader)))
			return std::nullopt;

		UINT32 pathLen = 0;
		if (FAILED(localLoader->GetFilePathLengthFromKey(refKey, refKeySize, &pathLen)))
			return std::nullopt;

		std::wstring filePath(pathLen + 1, L'\0');
		if (FAILED(localLoader->GetFilePathFromKey(refKey, refKeySize, filePath.data(), pathLen + 1)))
			return std::nullopt;
		filePath.resize(pathLen);

		return FontSource{ StrUtils::Narrow(filePath), static_cast<FT_Long>(fontFace->GetIndex()) };
	}

private:
	ComPtr<IDWriteFactory2> m_factory;
	ComPtr<IDWriteFontFallback> m_fallback;
	ComPtr<IDWriteFontCollection> m_fontCollection;
};

DirectWriteFallback& GetDirectWriteFallback()
{
	static DirectWriteFallback dwFallback;
	return dwFallback;
}

class FreeTypeInternal
{
public:
	FreeTypeInternal(const std::string& faceName, int fontSize)
		: baseFaceName(faceName), fontSize(fontSize)
	{
		GetFtLib().Setup();

		if (GetFtLib().FT_Init_FreeType(&ftLib))
			throw std::runtime_error("ERROR::FREETYPE: Could not initialise FreeType Library");

		AddFont(WinUtils::GetFontFilename(faceName));
		// Add colour emoji font as first fallback
		AddFont(WinUtils::GetFontFilename("Segoe UI Emoji"));

		if (!GetDirectWriteFallback().IsAvailable())
		{
			auto linkedFonts = WinUtils::GetLinkedFonts(faceName);
			if (linkedFonts.empty())
				linkedFonts = WinUtils::GetLinkedFonts("Lucida Sans Unicode");

			for (const auto& linkedFont : linkedFonts)
				AddFont(linkedFont);
		}
	}
	~FreeTypeInternal()
	{
		fonts.clear();
		GetFtLib().FT_Done_FreeType(ftLib);
	}

	FTI_Font& CreateFont(const FontSource& source)
	{
		auto it = fonts.find(source);
		if (it == fonts.end())
		{
			fonts[source] = std::make_unique<FTI_Font>(ftLib, source.fileName, source.faceIndex, fontSize);
			it = fonts.find(source);
		}
		return *it->second.get();
	}

	GlyphPtr FindGlyphInFonts(char32_t character)
	{
		for (const auto& source : fontSources)
		{
			if (auto glyph = CreateFont(source).FindGlyph(character))
				return glyph;
		}

		if (auto fallbackSource = GetDirectWriteFallback().FindFont(baseFaceName, character))
		{
			if (std::find(fontSources.begin(), fontSources.end(), *fallbackSource) == fontSources.end())
			{
				fontSources.push_back(*fallbackSource);
				if (auto glyph = CreateFont(*fallbackSource).FindGlyph(character))
					return glyph;
			}
		}

		return nullptr;
	}

	int GetKerning(int firstGlyphIndex, int secondGlyphIndex)
	{
		return CreateFont(fontSources.front()).GetKerning(firstGlyphIndex, secondGlyphIndex);
	}

	int GetLineAscent()
	{
		if (fontSources.empty())
			return 0;
		return CreateFont(fontSources.front()).GetLineAscent() / 64;
	}
	int GetLineDescent()
	{
		if (fontSources.empty())
			return 0;
		return CreateFont(fontSources.front()).GetLineDescent() / 64;
	}

private:
	void AddFont(std::string fontFilename)
	{
		if (!FileUtils::FileExists(fontFilename))
		{
			fontFilename = WinUtils::GetWindowsFontPath() + fontFilename;
			if (!FileUtils::FileExists(fontFilename))
				return;
		}
		FontSource source{ std::move(fontFilename), 0 };
		if (std::find(fontSources.begin(), fontSources.end(), source) == fontSources.end())
			fontSources.push_back(std::move(source));
	}

	FT_Library ftLib;

	std::string baseFaceName;
	std::vector<FontSource> fontSources;
	std::map<FontSource, std::unique_ptr<FTI_Font>> fonts;
	int fontSize;
};

FreeTypeFont::FreeTypeFont(const std::string& faceName, int fontSize)
	: m_internal(std::make_unique<FreeTypeInternal>(faceName, fontSize))
{
}

int FreeTypeFont::GetLineAscent()
{
	return m_internal->GetLineAscent();
}

int FreeTypeFont::GetLineDescent()
{
	return m_internal->GetLineDescent();
}

FreeTypeFont::~FreeTypeFont() = default;

GlyphPtr FreeTypeFont::FindGlyph(char32_t character)
{
	if (auto glyph = m_internal->FindGlyphInFonts(character))
		return glyph;

	// Not found - use a fallback character
	static constexpr std::array<char32_t, 3> fallbackChars { UnicodeReplacementChar, TofuChar, U'?' };
	for (auto fallbackChar : fallbackChars)
	{
		if (auto glyph = m_internal->FindGlyphInFonts(fallbackChar))
			return glyph;
	}
	// Unlikely to get here but just in case - throw an error
	throw std::runtime_error("Unable to find glyph for character " + GetUnicodeOutput(character) + " and no more fallbacks available!");
}

std::unique_ptr<CharData> FreeTypeFont::LoadGlyphData(char32_t character, bool& anyColourGlyphs)
{
	auto glyph = (FT_GlyphSlot)FindGlyph(character);
	bool coloured = (glyph->bitmap.pixel_mode == FT_PIXEL_MODE_BGRA);
	if (coloured)
		anyColourGlyphs = true;

	auto advance = glyph->advance.x;
	if (character == U'\t')
		advance *= 4;	// 4 spaces

	return std::make_unique<CharData>(glyph->glyph_index, advance, glyph->bitmap.width, glyph->bitmap.rows, glyph->bitmap_left, glyph->bitmap_top, coloured, glyph->bitmap.buffer);
}

int FreeTypeFont::CalcKern(int firstChar, int secondChar)
{
	return m_internal->GetKerning(firstChar, secondChar);	// Use main font for kerning calculations
}
