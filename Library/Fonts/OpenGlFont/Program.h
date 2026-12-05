#pragma once

typedef unsigned int GLuint;
typedef unsigned int GLenum; 
typedef unsigned char byte;

namespace OGL
{
	class Program
	{
	public:
		Program(const std::string& vertexShaderSource, const std::string& geometryShaderSource, const std::string& fragmentShaderSource, const std::vector<Attrib>& attribs);
		void CreateVertexObjects(const std::vector<Attrib>& attribs, const std::vector<float>& vertices, size_t dataSize, bool calculateTangents = false);
		void BindBuffers(size_t dataSize, const void* vertices);

	protected:
		GLuint CreateVBO(GLuint VAO, const std::vector<Attrib>& attribs, const byte* data, size_t dataSize, int firstAttrib, int incAttribs);
		void AddShader(GLenum type, const std::string& filename);
		void LinkProgram();
		void CheckAttributes(const std::vector<Attrib>& attribs);

	private:
		GLuint shaderProgram = 0;
		GLuint fontVAO = 0;
		GLuint fontInstVBO = 0;
		std::vector<GLuint> shaders;
	};
}