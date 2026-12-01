#include "KingdomEngine/Renderer/OpenGL/Sprite.h"

namespace KE
{
	Sprite::Sprite()
		: ownsTexture(true)
		, contextGeneration(0)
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
		Draw(modelTransform, glm::vec4(0.0f, 0.0f, 1.0f, 1.0f));
	}

	void Sprite::Draw(const glm::mat4& modelTransform, const glm::vec4& textureRect)
	{
		if (!texture)
			return;
		if (contextGeneration != Renderer::GetContextGeneration())
			Initialize();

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
		GLuint textureRectLoc = glGetUniformLocation(shader.GetID(), "textureRect");
		glUniform4fv(textureRectLoc, 1, glm::value_ptr(textureRect));

		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		vao.Unbind();
		texture->Unbind();
		glUseProgram(0);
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
	}
}
