#ifndef GL_CONTEXT_H
#define GL_CONTEXT_H

#include <glad/glad.h>
#include <SDL/SDL.h>

#include <cstdint>

#include "KingdomEngine/Renderer/OpenGL/Framebuffer.h"
#include "KingdomEngine/Renderer/OpenGL/Shader.h"
#include "KingdomEngine/Core/Color.h"

namespace KE
{
	enum GLVersion
	{
		OpenGL3,
		OpenGL2
	};

	struct OpenGLVersion
	{
        int majorVersion = 2;
		int minorVersion = 1;
		GLVersion glVersion = OpenGL2;
	};

	class Renderer
	{
	public:
		static void Init();
		static void SetContext(SDL_Window* window);
		static void ClearContext();
		static void InitGL();
		static void CheckOpenGLVersion(SDL_Window* window);
		static void Clear();

		static void SetGLVersion(GLVersion version_);
		static SDL_GLContext& GetContext() { return glContext; }
		static std::uint64_t GetContextGeneration() { return contextGeneration; }
		static Color& GetClearColor() { return clearColor; }
		static OpenGLVersion& GetVersion() { return version; }

		static Framebuffer& GetFramebuffer() { return framebuffer; }
		static Shader& GetDefaultShader() { return defaultShader; }
		static Shader& GetMeshShader() { return meshShader; }

	private:
		static OpenGLVersion version;
		static SDL_GLContext glContext;
		static std::uint64_t contextGeneration;
		static Color clearColor;
		static Framebuffer framebuffer;
		static Shader defaultShader;
		static Shader meshShader;
	};
}

#endif
