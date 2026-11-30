#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <glad/glad.h>

#include <string>

namespace KE
{
	class Framebuffer
	{
	public:
		Framebuffer();

		void Create(int width, int height);
		void Resize(int width, int height);
		void Bind();
		void Unbind();
		void Delete();
		void LogStatus(const std::string& reason);
		GLuint GetTextureID() const { return framebufferTexture; }
		void Draw(int width, int height);

	private:
		GLuint FBO;
		GLuint RBO;
		GLuint rectVAO, rectVBO;
		GLuint framebufferTexture;
		int width;
		int height;
	};
}

#endif
