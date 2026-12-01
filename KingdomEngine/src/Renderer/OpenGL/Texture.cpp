#include "KingdomEngine/Renderer/OpenGL/Texture.h"
#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Renderer/Renderer.h"

namespace KE
{
	Texture::Texture()
		: type(""), ID(0), unit(0), format(GL_RGBA), width(0), height(0), contextGeneration(0)
	{

	}

	bool Texture::LoadTexture(const std::string& imagePath, const std::string& textureType, GLenum slot, GLenum pixelType)
	{
		type = textureType;
		int widthImg = 0;
		int heightImg = 0;
		stbi_set_flip_vertically_on_load(true);
		unsigned char* bytes = stbi_load(imagePath.c_str(), &widthImg, &heightImg, nullptr, STBI_rgb_alpha);
		if (!bytes)
		{
			LOG_ERROR("Failed to decode texture file: " + imagePath);
			LOG_ERROR("ERROR: " + std::string(stbi_failure_reason()));
			return false;
		}

		if (widthImg <= 0 || heightImg <= 0)
		{
			stbi_image_free(bytes);
			LOG_ERROR("Texture has invalid dimensions: " + imagePath);
			return false;
		}

		if (!Renderer::GetContext())
		{
			stbi_image_free(bytes);
			LOG_ERROR("Cannot upload texture without an active OpenGL context: " + imagePath);
			return false;
		}

		GLint activeTextureBefore = 0;
		GLint textureBindingBefore = 0;
		glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTextureBefore);
		glActiveTexture(GL_TEXTURE0 + slot);
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &textureBindingBefore);
		glActiveTexture(static_cast<GLenum>(activeTextureBefore));

		const GLuint previousTextureID = ID;
		const bool previousTextureWasDeleted = ID != 0 &&
			contextGeneration == Renderer::GetContextGeneration() && Renderer::GetContext();
		if (previousTextureWasDeleted)
			glDeleteTextures(1, &ID);
		glGenTextures(1, &ID);
		if (ID == 0)
		{
			stbi_image_free(bytes);
			LOG_ERROR("OpenGL did not create a texture object for: " + imagePath);
			return false;
		}

		contextGeneration = Renderer::GetContextGeneration();
		glActiveTexture(GL_TEXTURE0 + slot);
		unit = slot;
		glBindTexture(GL_TEXTURE_2D, ID);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
			glad_glGenerateMipmap ? GL_NEAREST_MIPMAP_LINEAR : GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

		format = GL_RGBA;

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, widthImg, heightImg, 0, format, pixelType, bytes);
		if (glad_glGenerateMipmap)
		{
			glGenerateMipmap(GL_TEXTURE_2D);
		}
		else
		{
			LOG_WARN("Mipmap generation is unavailable; using a non-mipmapped texture filter");
		}
		width = widthImg;
		height = heightImg;

		stbi_image_free(bytes);
		const GLuint bindingToRestore = previousTextureWasDeleted && previousTextureID != 0 &&
			textureBindingBefore == static_cast<GLint>(previousTextureID)
			? 0
			: static_cast<GLuint>(textureBindingBefore);
		glBindTexture(GL_TEXTURE_2D, bindingToRestore);
		glActiveTexture(static_cast<GLenum>(activeTextureBefore));
		const bool textureObjectValid = glIsTexture(ID) == GL_TRUE;
		if (!textureObjectValid)
			LOG_ERROR("OpenGL texture creation failed: " + imagePath);
		return textureObjectValid;
	}

	bool Texture::LoadTextureFromRGBA(const unsigned char* pixels, int widthImg, int heightImg, GLenum slot)
	{
		if (!pixels || widthImg <= 0 || heightImg <= 0)
		{
			LOG_ERROR("Cannot create a texture from invalid RGBA pixel data");
			return false;
		}
		if (!Renderer::GetContext())
		{
			LOG_ERROR("Cannot upload RGBA pixels without an active OpenGL context");
			return false;
		}

		GLint activeTextureBefore = 0;
		GLint textureBindingBefore = 0;
		glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTextureBefore);
		glActiveTexture(GL_TEXTURE0 + slot);
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &textureBindingBefore);
		glActiveTexture(static_cast<GLenum>(activeTextureBefore));

		const GLuint previousTextureID = ID;
		const bool previousTextureWasDeleted = ID != 0 &&
			contextGeneration == Renderer::GetContextGeneration() && Renderer::GetContext();
		if (previousTextureWasDeleted)
			glDeleteTextures(1, &ID);
		glGenTextures(1, &ID);
		if (ID == 0)
		{
			LOG_ERROR("OpenGL did not create a texture object for RGBA pixel data");
			return false;
		}

		contextGeneration = Renderer::GetContextGeneration();
		unit = slot;
		format = GL_RGBA;
		width = widthImg;
		height = heightImg;

		glActiveTexture(GL_TEXTURE0 + slot);
		glBindTexture(GL_TEXTURE_2D, ID);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, widthImg, heightImg, 0,
			GL_RGBA, GL_UNSIGNED_BYTE, pixels);

		const GLuint bindingToRestore = previousTextureWasDeleted &&
			textureBindingBefore == static_cast<GLint>(previousTextureID)
			? 0
			: static_cast<GLuint>(textureBindingBefore);
		glBindTexture(GL_TEXTURE_2D, bindingToRestore);
		glActiveTexture(static_cast<GLenum>(activeTextureBefore));

		if (glIsTexture(ID) != GL_TRUE)
		{
			LOG_ERROR("OpenGL texture creation failed for RGBA pixel data");
			return false;
		}
		return true;
	}

	void Texture::TextureUnit(Shader& shader, const std::string& uniform, GLuint unit)
	{
		GLuint textureUniform = glGetUniformLocation(shader.GetID(), uniform.c_str());
		shader.Activate();
		glUniform1i(textureUniform, unit);
	}

	void Texture::Bind()
	{
		glActiveTexture(GL_TEXTURE0 + unit);
		glBindTexture(GL_TEXTURE_2D, ID);
	}

	void Texture::Unbind()
	{
		glBindTexture(GL_TEXTURE_2D, 0);
	}

	void Texture::Delete()
	{
		if (ID != 0 && contextGeneration == Renderer::GetContextGeneration() && Renderer::GetContext())
			glDeleteTextures(1, &ID);
		ID = 0;
		width = 0;
		height = 0;
		contextGeneration = 0;
	}

	void Texture::Forget()
	{
		ID = 0;
		width = 0;
		height = 0;
		contextGeneration = 0;
	}
}
