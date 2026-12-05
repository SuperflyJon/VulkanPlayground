#pragma once

extern GLuint CreateBufferFloatArray(GLuint program, const std::vector<Attrib>& attribs, const std::vector<float>& vertices, bool calculateTangents, int firstAttrib, int incAttribs);
extern GLuint CreateVBO(GLuint VAO, GLuint program, const std::vector<Attrib>& attribs, const byte* data, size_t dataSize, int firstAttrib, int incAttribs);
extern GLuint CreateProgramWithGeometryShader(const std::string& vertexShaderSource, const std::string& geometryShaderSource, const std::string& fragmentShaderSource, const std::vector<Attrib>& attribs);
