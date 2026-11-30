#include "KIngdomEngine/Renderer/OpenGL/VAO.h"

namespace KE
{
	VAO::VAO()
		: ID(0)
	{
		
	}

	void VAO::Create()
	{
		if (glad_glGenVertexArrays)
			glGenVertexArrays(1, &ID);
	}

	void VAO::LinkAttrib(VBO& vbo, GLuint layout, GLuint numComponents, GLenum type, GLsizeiptr stride, void* offset)
	{
		vbo.Bind();
		glVertexAttribPointer(layout, numComponents, type, GL_FALSE, stride, offset);
		glEnableVertexAttribArray(layout);
		vbo.Unbind();
	}

	void VAO::Bind()
	{
		if (ID != 0 && glad_glBindVertexArray)
			glBindVertexArray(ID);
	}

	void VAO::Unbind()
	{
		if (glad_glBindVertexArray)
			glBindVertexArray(0);
	}

	void VAO::Delete()
	{
		if (glad_glDeleteVertexArrays && ID != 0)
			glDeleteVertexArrays(1, &ID);
		ID = 0;
	}
}