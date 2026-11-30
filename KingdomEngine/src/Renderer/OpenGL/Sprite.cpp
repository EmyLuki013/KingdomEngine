#include "KingdomEngine/Renderer/OpenGL/Sprite.h"

#include "KingdomEngine/Core/Log.h"

#include <chrono>

namespace KE
{
	Sprite::Sprite()
		: ownsTexture(true)
		, contextGeneration(0)
		, drawDiagnosticLogged(false)
		, shader(Renderer::GetDefaultShader())
		, transform(glm::mat4(1.0f))
	{

	}

	Sprite::~Sprite()
	{
		Delete();
	}

	bool Sprite::LoadTexture(const std::string& texturePath)
	{
		if (!texture || !ownsTexture)
		{
			texture = std::make_shared<Texture>();
			ownsTexture = true;
		}
		if (!texture->LoadTexture(texturePath, "diffuse", 0, GL_UNSIGNED_BYTE))
			return false;

		if (contextGeneration != Renderer::GetContextGeneration())
			Initialize();
		return true;
	}

	void Sprite::SetTexture(const std::shared_ptr<Texture>& sharedTexture)
	{
		if (texture == sharedTexture && !ownsTexture)
		{
			if (contextGeneration != Renderer::GetContextGeneration())
				Initialize();
			return;
		}

		if (ownsTexture && texture)
			texture->Delete();
		texture = sharedTexture;
		ownsTexture = false;
		if (texture && contextGeneration != Renderer::GetContextGeneration())
			Initialize();
	}

	void Sprite::Draw()
	{
		Draw(transform);
	}

	void Sprite::Draw(const glm::mat4& modelTransform)
	{
		if (!texture)
			return;
		if (contextGeneration != Renderer::GetContextGeneration())
			Initialize();

		const auto drawStart = std::chrono::steady_clock::now();
		shader.Activate();
		texture->Bind();

		vao.Bind();
		if (!glad_glBindVertexArray || !glad_glGenVertexArrays || !glad_glDeleteVertexArrays)
		{
			vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, 5 * sizeof(float), nullptr);
			vao.LinkAttrib(vbo, 1, 2, GL_FLOAT, 5 * sizeof(float),
				reinterpret_cast<void*>(3 * sizeof(float)));
			ebo.Bind();
		}

		GLuint transformLoc = glGetUniformLocation(shader.GetID(), "transform");
		glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(modelTransform));

		const auto gpuDrawStart = std::chrono::steady_clock::now();
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
		const auto gpuDrawEnd = std::chrono::steady_clock::now();

		vao.Unbind();
		texture->Unbind();
		glUseProgram(0);

		if (!drawDiagnosticLogged)
		{
			//Renderer::LogOpenGLErrors("first sprite draw");
			const double setupMilliseconds =
				std::chrono::duration<double, std::milli>(gpuDrawStart - drawStart).count();
			const double drawMilliseconds =
				std::chrono::duration<double, std::milli>(gpuDrawEnd - gpuDrawStart).count();
			const double totalMilliseconds =
				std::chrono::duration<double, std::milli>(gpuDrawEnd - drawStart).count();
			LOG_INFO("First sprite draw: texture_id=" + std::to_string(texture->GetID()) +
				", setup_ms=" + std::to_string(setupMilliseconds) +
				", draw_call_ms=" + std::to_string(drawMilliseconds) +
				", total_ms=" + std::to_string(totalMilliseconds));
			drawDiagnosticLogged = true;
		}
	}

	void Sprite::Delete()
	{
		if (Renderer::GetContext() && contextGeneration == Renderer::GetContextGeneration())
		{
			vao.Delete();
			vbo.Delete();
			ebo.Delete();
		}
		if (ownsTexture && texture)
			texture->Delete();
		texture.reset();
		ownsTexture = false;
		contextGeneration = 0;
	}

	void Sprite::SetPosition(float x, float y)
	{
		position.x = x;
		position.y = y;
		transform = glm::translate(glm::mat4(1.0f), glm::vec3(position.x, position.y, 0.0f));
	}

	void Sprite::SetScale(float scaleX, float scaleY)
	{
		scale.x = scaleX;
		scale.y = scaleY;
		transform = glm::scale(transform, glm::vec3(scale.x, scale.y, 1.0f));
	}

	void Sprite::SetRotation(float degrees)
	{
		rotationDegrees = degrees;
		transform = glm::rotate(transform, glm::radians(rotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	}

	void Sprite::Initialize()
	{
		const auto initializeStart = std::chrono::steady_clock::now();
		float vertices[] = {
			// positions          // texture coords
			 0.5f,  0.5f, 0.0f,   1.0f, 1.0f, // top right
			 0.5f, -0.5f, 0.0f,   1.0f, 0.0f, // bottom right
			-0.5f, -0.5f, 0.0f,   0.0f, 0.0f, // bottom left
			-0.5f,  0.5f, 0.0f,   0.0f, 1.0f  // top left
		};

		unsigned int indices[] = {
			0, 1, 3,
			1, 2, 3
		};

		vao.Create();
		vao.Bind();

		vbo.Create(vertices, sizeof(vertices));
		ebo.Create(indices, sizeof(indices));

		vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, 5 * sizeof(float), (void*)0);
		vao.LinkAttrib(vbo, 1, 2, GL_FLOAT, 5 * sizeof(float), (void*)(3 * sizeof(float)));

		vao.Unbind();
		vbo.Unbind();
		ebo.Unbind();
		contextGeneration = Renderer::GetContextGeneration();
		Renderer::LogOpenGLErrors("sprite geometry initialization");
		const double initializeMilliseconds =
			std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - initializeStart).count();
		LOG_INFO("Sprite geometry initialized: context_generation=" +
			std::to_string(contextGeneration) + ", elapsed_ms=" +
			std::to_string(initializeMilliseconds));
	}
}
