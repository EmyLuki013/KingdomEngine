#ifndef TEXTURE_H
#define TEXTURE_H

#include <stb/stb_image.h>

#include <cstdint>

#include "KingdomEngine/Renderer/OpenGL/Shader.h"

namespace KE
{
	class Texture
	{
	public:
		std::string type;

		Texture();

        bool LoadTexture(const std::string& imagePath, const std::string& textureType, GLenum slot, GLenum pixelType);
		bool LoadTextureFromRGBA(const unsigned char* pixels, int width, int height, GLenum slot);
		void TextureUnit(Shader& shader, const std::string& uniform, GLuint unit);
		void Bind();
		void Unbind();
		void Delete();
		void Forget();
		
		GLuint GetID() const { return ID; }
		int GetWidth() const { return width; }
		int GetHeight() const { return height; }

	private:
		GLuint ID;
		GLuint unit;
		GLenum format;
		int width;
		int height;
		std::uint64_t contextGeneration;

	};
}

#endif
