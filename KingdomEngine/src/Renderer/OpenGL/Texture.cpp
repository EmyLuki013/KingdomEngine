#include "KingdomEngine/Renderer/OpenGL/Texture.h"
#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Renderer/Renderer.h"

#include <chrono>

namespace KE
{
	Texture::Texture()
		: type(""), ID(0), unit(0), format(GL_RGBA), width(0), height(0), contextGeneration(0)
	{

	}

	bool Texture::LoadTexture(const std::string& imagePath, const std::string& textureType, GLenum slot, GLenum pixelType)
	{
		type = textureType;
		const auto decodeStart = std::chrono::steady_clock::now();
		int widthImg = 0;
		int heightImg = 0;
		stbi_set_flip_vertically_on_load(true);
		unsigned char* bytes = stbi_load(imagePath.c_str(), &widthImg, &heightImg, nullptr, STBI_rgb_alpha);
		const double decodeMilliseconds =
			std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - decodeStart).count();

		if (bytes)
		{
			LOG_INFO("Decoded texture file: " + imagePath + " (" + std::to_string(widthImg) + "x" +
				std::to_string(heightImg) + ", " + std::to_string(decodeMilliseconds) + " ms)");
		}
		else
		{
			LOG_ERROR("Failed to decode texture file: " + imagePath + " (" +
				std::to_string(decodeMilliseconds) + " ms)");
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

		Renderer::LogOpenGLErrors("before texture upload for '" + imagePath + "'");
		GLint activeTextureBefore = 0;
		GLint textureBindingBefore = 0;
		GLint framebufferBefore = 0;
		glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTextureBefore);
		glActiveTexture(GL_TEXTURE0 + slot);
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &textureBindingBefore);
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebufferBefore);
		glActiveTexture(static_cast<GLenum>(activeTextureBefore));
		LOG_INFO("Texture upload starting: path='" + imagePath + "', context_generation=" +
			std::to_string(Renderer::GetContextGeneration()) + ", framebuffer=" +
			std::to_string(framebufferBefore) + ", active_texture=" +
			std::to_string(activeTextureBefore) + ", bound_texture=" +
			std::to_string(textureBindingBefore));

		const auto uploadStart = std::chrono::steady_clock::now();
		const GLuint previousTextureID = ID;
		const bool previousTextureWasDeleted = ID != 0 &&
			contextGeneration == Renderer::GetContextGeneration() && Renderer::GetContext();
		if (previousTextureWasDeleted)
			glDeleteTextures(1, &ID);
		glGenTextures(1, &ID);
		Renderer::LogOpenGLErrors("texture creation for '" + imagePath + "'");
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
		Renderer::LogOpenGLErrors("texture parameter setup for '" + imagePath + "'");

		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, widthImg, heightImg, 0, format, pixelType, bytes);
		Renderer::LogOpenGLErrors("pixel upload for '" + imagePath + "'");
		if (glad_glGenerateMipmap)
		{
			glGenerateMipmap(GL_TEXTURE_2D);
			Renderer::LogOpenGLErrors("mipmap generation for '" + imagePath + "'");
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
		GLint activeTextureAfter = 0;
		GLint textureBindingAfter = 0;
		GLint framebufferAfter = 0;
		glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTextureAfter);
		glActiveTexture(GL_TEXTURE0 + slot);
		glGetIntegerv(GL_TEXTURE_BINDING_2D, &textureBindingAfter);
		glActiveTexture(static_cast<GLenum>(activeTextureBefore));
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebufferAfter);
		Renderer::LogOpenGLErrors("texture state inspection for '" + imagePath + "'");
		const double uploadMilliseconds =
			std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - uploadStart).count();
		const bool textureObjectValid = glIsTexture(ID) == GL_TRUE;
		Renderer::LogOpenGLErrors("texture validation for '" + imagePath + "'");
		LOG_INFO("Texture upload finished: path='" + imagePath + "', id=" + std::to_string(ID) +
			", size=" + std::to_string(width) + "x" + std::to_string(height) + ", " +
			std::to_string(uploadMilliseconds) + " ms, active_texture=" +
			std::to_string(activeTextureAfter) + ", bound_texture=" +
			std::to_string(textureBindingAfter) + ", framebuffer=" +
			std::to_string(framebufferAfter) + ", is_texture=" +
			std::to_string(textureObjectValid));
		if (framebufferBefore != framebufferAfter)
			LOG_ERROR("Framebuffer binding changed during texture upload for: " + imagePath);
		return textureObjectValid;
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
