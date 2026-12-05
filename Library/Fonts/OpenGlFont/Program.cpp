#include "pch.h"
//#include "resource.h"
//#include "BitmapFont.h"
#include "OGLFontRenderer.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <vector>

static const char* GLTypeName(GLenum type)
{
	switch (type)
	{
	case GL_FLOAT:
		return "float";
	case GL_INT:
		return "int";
	case GL_UNSIGNED_INT:
		return "unsigned int";
	case GL_SHORT:
		return "short";
	case GL_UNSIGNED_SHORT:
		return "unsigned short";
	default:
		return "not sure of type...";
	}
}

GLuint CreateShader(GLenum type, const std::string& filename)
{
	std::ifstream file(filename);
	if (!file)
	{
		file.open("Shaders\\" + filename);
		if (!file)
		{
			file.open("..\\Support\\Shaders\\" + filename);
			if (!file)
			{
				file.open("..\\..\\OpenGLFont\\Shaders\\" + filename);
				if (!file)
				{
					throw _strdup(("Failed to read file: " + filename).c_str());
				}
			}
		}
	}
	std::string fileContents = std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	const char* source = fileContents.c_str();

	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, NULL);
	glCompileShader(shader);

	// Check for shader errors
	GLint success;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		GLchar infoLog[512];
		glGetShaderInfoLog(shader, 512, NULL, infoLog);
		std::cout << filename << " - ERROR::SHADER::";
		switch (type)
		{
		case GL_VERTEX_SHADER:
			std::cout << "VERTEX";
			break;
		case GL_FRAGMENT_SHADER:
			std::cout << "FRAGMENT";
			break;
		case GL_GEOMETRY_SHADER:
			std::cout << "GEOMETRY";
			break;
		}
		std::cout << "::COMPILATION_FAILED\n" << infoLog << std::endl;
	}

	return shader;
}

/// Active user-defined shader attribute metadata queried from a linked program.
struct ActiveAttribInfo
{
	GLint loc;
	std::string name;
	GLenum type;
};

/// Returns active user-defined attributes, excluding built-in inputs (e.g. gl_InstanceID) that have location -1.
static std::vector<ActiveAttribInfo> GetActiveUserAttributes(GLuint program)
{
	GLint value = 0;
	glGetProgramiv(program, GL_ACTIVE_ATTRIBUTES, &value);
	if (value < 0)
		throw "unexpected";

	GLint maxAttribLen = 0;
	glGetProgramiv(program, GL_ACTIVE_ATTRIBUTE_MAX_LENGTH, &maxAttribLen);
	std::vector<char> nameBuf(std::max(maxAttribLen, 1));

	std::vector<ActiveAttribInfo> result;
	result.reserve(value);
	for (GLint i = 0; i < value; i++)
	{
		GLsizei len = 0;
		GLint size = 0;
		GLenum type = 0;
		glGetActiveAttrib(program, i, (GLsizei)nameBuf.size(), &len, &size, &type, nameBuf.data());

		GLint attribLoc = glGetAttribLocation(program, nameBuf.data());
		if (attribLoc >= 0)
			result.push_back({ attribLoc, nameBuf.data(), type });
	}
	return result;
}

OGL::Program::Program(const std::string& vertexShaderSource, const std::string& geometryShaderSource, const std::string& fragmentShaderSource, const std::vector<Attrib>& attribs)
{
	if (!glCreateShader)
		glewInit();

	const bool hasGeometryShader = !geometryShaderSource.empty();
	GLuint vertexShader = CreateShader(GL_VERTEX_SHADER, vertexShaderSource + ".vert");
	GLuint fragmentShader = CreateShader(GL_FRAGMENT_SHADER, fragmentShaderSource + ".frag");
	GLuint geometryShader = 0;
	if (hasGeometryShader)
		geometryShader = CreateShader(GL_GEOMETRY_SHADER, geometryShaderSource + ".geom");

	shaderProgram = glCreateProgram();

	for (unsigned int attribNum = 0; attribNum < attribs.size(); attribNum++)
	{
		glBindAttribLocation(shaderProgram, attribNum, attribs[attribNum].name);
	}

	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	if (hasGeometryShader)
		glAttachShader(shaderProgram, geometryShader);

	glLinkProgram(shaderProgram);

	GLint success;
	glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success) {
		GLchar infoLog[512];
		glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
		std::cout << "ERROR::PROGRAM::LINKER_FAILED\n" << infoLog << std::endl;
	}
	else
	{	// Check attribs are in use
		auto activeAttribs = GetActiveUserAttributes(shaderProgram);
		unsigned int numProgramAttribs = (unsigned int)activeAttribs.size();
		if (numProgramAttribs > attribs.size() && attribs.size() > 0)
		{
			std::cout << "Program has " << numProgramAttribs << " attributes, but only expected " << attribs.size() << "!\n";
		}

		size_t testSize = std::max((size_t)numProgramAttribs, attribs.size());
		for (const auto& info : activeAttribs)
			testSize = std::max(testSize, (size_t)info.loc + 1);

		std::vector<std::string> attribNames(testSize);
		std::vector<Attrib> testAttribs(testSize);
		for (const auto& info : activeAttribs)
		{
			attribNames[info.loc] = info.name;
			const char* namePtr = attribNames[info.loc].c_str();
			switch (info.type)
			{
			case GL_FLOAT:
				testAttribs[info.loc] = { namePtr, 1, GL_FLOAT };
				break;
			case GL_FLOAT_VEC2:
				testAttribs[info.loc] = { namePtr, 2, GL_FLOAT };
				break;
			case GL_FLOAT_VEC3:
				testAttribs[info.loc] = { namePtr, 3, GL_FLOAT };
				break;
			case GL_FLOAT_VEC4:
				testAttribs[info.loc] = { namePtr, 4, GL_FLOAT };
				break;
			case GL_UNSIGNED_INT_VEC2:
				testAttribs[info.loc] = { namePtr, 2, GL_UNSIGNED_INT };	// Hmmm short vs int (probably needs rethinking)
				break;
			default:
				std::cout << "Unexpected attribute type!\n";
				break;
			}
		}

		for (unsigned int attribNum = 0; attribNum < attribs.size(); attribNum++)
		{
			bool progAttribValid = (attribNum < testAttribs.size() && testAttribs[attribNum].name != nullptr);
			if (*attribs[attribNum].name && (!progAttribValid || strcmp(attribs[attribNum].name, testAttribs[attribNum].name)))
			{
				std::cout << "Expected attribute " << attribs[attribNum].name << " not found";
				if (progAttribValid)
					std::cout << ", " << testAttribs[attribNum].name << " found instead";
				std::cout << "\n";
			}
			if (progAttribValid)
			{
				if (attribs[attribNum].numDataPoints != testAttribs[attribNum].numDataPoints)
				{
					std::cout << "Attribute " << testAttribs[attribNum].name << " is size " << testAttribs[attribNum].numDataPoints << " expected size " << attribs[attribNum].numDataPoints << "!\n";
				}
				if (attribs[attribNum].type != testAttribs[attribNum].type)
				{
					if (!(attribs[attribNum].type == GL_UNSIGNED_SHORT && testAttribs[attribNum].type == GL_UNSIGNED_INT))	// Allowable conversion - there are others...
						std::cout << "Attribute " << testAttribs[attribNum].name << " is type " << GLTypeName(testAttribs[attribNum].type) << " expected type " << GLTypeName(attribs[attribNum].type) << "!\n";
				}
			}
		}
	}

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);
	if (hasGeometryShader)
		glDeleteShader(geometryShader);

	glUseProgram(shaderProgram);
}

int sizeoftype(GLenum type)
{
	switch (type)
	{
	case GL_FLOAT:
		return sizeof(float);
		break;
	case GL_INT:
	case GL_UNSIGNED_INT:
		return sizeof(int);
		break;
	case GL_SHORT:
	case GL_UNSIGNED_SHORT:
		return sizeof(short);
		break;
	default:
		throw "Unexpected type";
	}
}

float* CalcTangents(const std::vector<Attrib>& attribs, int firstAttrib, const float* vertices, size_t& dataSize)
{
	int stride = 0;
	int posAttribOffset = -1;
	int texAttribOffset = -1;
	for (unsigned int attribNum = firstAttrib; attribNum < attribs.size(); attribNum++)
	{
		if (!strcmp(attribs[attribNum].name, "positionAttrib"))
			posAttribOffset = stride;
		if (!strcmp(attribs[attribNum].name, "texCoordAttrib"))
			texAttribOffset = stride;

		stride += attribs[attribNum].numDataPoints * sizeoftype(attribs[attribNum].type);
	}

	int floatStride = stride / sizeof(float);
	posAttribOffset /= sizeof(float);
	texAttribOffset /= sizeof(float);

	auto numVertices = dataSize / (floatStride - 3) / sizeof(float);
	float* buffer = new float[numVertices * floatStride];
	dataSize = sizeof(float) * numVertices * floatStride;

	float* newVertices = buffer;
	for (unsigned int attribNum = 0; attribNum < numVertices; attribNum += 3)
	{
		const float* v1 = vertices;
		const float* v2 = vertices + (floatStride - 3);
		const float* v3 = vertices + 2 * (floatStride - 3);

		// calculate tangent
		glm::vec3 pos1 = glm::vec3(v1[posAttribOffset + 0], v1[posAttribOffset + 1], v1[posAttribOffset + 2]);
		glm::vec3 pos2 = glm::vec3(v2[posAttribOffset + 0], v2[posAttribOffset + 1], v2[posAttribOffset + 2]);
		glm::vec3 pos3 = glm::vec3(v3[posAttribOffset + 0], v3[posAttribOffset + 1], v3[posAttribOffset + 2]);
		glm::vec2 uv1 = glm::vec2(v1[texAttribOffset + 0], v1[texAttribOffset + 1]);
		glm::vec2 uv2 = glm::vec2(v2[texAttribOffset + 0], v2[texAttribOffset + 1]);
		glm::vec2 uv3 = glm::vec2(v3[texAttribOffset + 0], v3[texAttribOffset + 1]);

		glm::vec3 edge1 = pos2 - pos1;
		glm::vec3 edge2 = pos3 - pos1;
		glm::vec2 deltaUV1 = uv2 - uv1;
		glm::vec2 deltaUV2 = uv3 - uv1;

		GLfloat f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);

		glm::vec3 tangent;
		tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
		tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
		tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);
		tangent = glm::normalize(tangent);

		// Copy vertices and add tangent (same for all 3)
		for (int c = 0; c < 3; c++)
		{
			memcpy(newVertices, vertices, sizeof(float) * (floatStride - 3));	// Copy data
			newVertices[floatStride - 3] = tangent.x;
			newVertices[floatStride - 2] = tangent.y;
			newVertices[floatStride - 1] = tangent.z;
			// Move pointers on...
			newVertices += floatStride;
			vertices += floatStride - 3;
		}
	}
	return buffer;
}

void OGL::Program::CreateVertexObjects(const std::vector<Attrib>& attribs, const std::vector<float>& vertices, size_t dataSize, bool calculateTangents)
{
	// First 2 attributes are vertex + texutre
	const int NUM_MAIN_ATTRIBUTES = 2;

	glGenVertexArrays(1, &fontVAO);

	auto vertexDataSize = vertices.size() * sizeof(float);
	const float* vertexData = vertices.data();
	if (calculateTangents)
		vertexData = CalcTangents(attribs, 0, vertexData, vertexDataSize);	// Transform data to include tangents (not sure what this is for!)

	CreateVBO(fontVAO, attribs, (const byte*)vertexData, vertexDataSize, 0, NUM_MAIN_ATTRIBUTES);

	if (calculateTangents)
		delete[] vertexData;	// Tidy buffer with tangents added

	// Instance attributes - skip first 2
	fontInstVBO = CreateVBO(fontVAO, attribs, nullptr, dataSize, NUM_MAIN_ATTRIBUTES, 0);
}

void OGL::Program::BindBuffers(size_t dataSize, const void* vertices)
{
	glBindBuffer(GL_ARRAY_BUFFER, fontInstVBO);

	glBufferSubData(GL_ARRAY_BUFFER, 0, dataSize, vertices); // Be sure to use glBufferSubData and not glBufferData

	glBindVertexArray(fontVAO);
}

GLuint OGL::Program::CreateVBO(GLuint VAO, const std::vector<Attrib>& attribs, const byte* data, size_t dataSize, int firstAttrib, int incAttribs)
{
	unsigned int numProgramAttribs = (unsigned int)GetActiveUserAttributes(shaderProgram).size();

	int skipAttribs = (incAttribs == 0) ? 0 : (int)attribs.size() - incAttribs;

	if ((int)attribs.size() <= firstAttrib + skipAttribs)
	{
		std::cout << attribs.size() << " attributes passed but skipping " << firstAttrib + skipAttribs << "!\n";
	}

	int attributesExpected = 0;
	int stride = 0;
	for (unsigned int attribNum = firstAttrib; attribNum < attribs.size() - skipAttribs; attribNum++)
	{
		stride += attribs[attribNum].numDataPoints * sizeoftype(attribs[attribNum].type);
		if (*attribs[attribNum].name)
			attributesExpected++;
	}
	if ((int)numProgramAttribs != attributesExpected + skipAttribs + firstAttrib)
	{
		std::cout << "Program has " << numProgramAttribs << " attributes, but expected " << attribs.size() << "!\n";
	}

	glBindVertexArray(VAO);

	GLuint VBO;
	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, dataSize, data, data ? GL_STATIC_DRAW : GL_DYNAMIC_DRAW);

	size_t offset = 0;
	for (unsigned int attribNum = firstAttrib; attribNum < attribs.size() - skipAttribs; attribNum++)
	{
		if (*attribs[attribNum].name)
		{
			GLint attribLoc = glGetAttribLocation(shaderProgram, attribs[attribNum].name);
			if (attribLoc == -1)
			{
				std::cout << "Attribute " << attribs[attribNum].name << " not found!\n";
			}
			else if ((unsigned)attribLoc != attribNum)
			{
				std::cout << "Unexpected attrib number for " << attribs[attribNum].name << "\n";
			}

			switch (attribs[attribNum].type)
			{
			case GL_FLOAT:
				glVertexAttribPointer(attribNum, attribs[attribNum].numDataPoints, attribs[attribNum].type, GL_FALSE, stride, (GLvoid*)(offset));
				break;
			case GL_INT:
			case GL_UNSIGNED_INT:
			case GL_SHORT:
			case GL_UNSIGNED_SHORT:
				glVertexAttribIPointer(attribNum, attribs[attribNum].numDataPoints, attribs[attribNum].type, stride, (GLvoid*)(offset));
				break;
			default:
				throw "Unexpected type";
			}

			// Enable it even if not found in program (optimised out - VAO may be used in other programs)
			glEnableVertexAttribArray(attribNum);

			if (attribs[attribNum].instanced)
				glVertexAttribDivisor(attribNum, 1); // Tell OpenGL this is an instanced vertex attribute.
		}
		offset += attribs[attribNum].numDataPoints * sizeoftype(attribs[attribNum].type);
	}

	return VBO;
}
