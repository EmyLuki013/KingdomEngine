#include "KingdomEngine/Scene/MeshComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Renderer/Renderer.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace KE
{
	MeshComponent::MeshComponent(GameObject* gameObject)
		: Component(gameObject)
		, color(0.35f, 0.7f, 0.95f)
		, opacity(1.0f)
		, contextGeneration(0)
		, meshInitialized(false)
	{
	}

	MeshComponent::~MeshComponent()
	{
		if (meshInitialized && Renderer::GetContext() &&
			contextGeneration == Renderer::GetContextGeneration())
		{
			vao.Delete();
			vbo.Delete();
			ebo.Delete();
		}
	}

	void MeshComponent::SetColor(const glm::vec3& value)
	{
		if (!std::isfinite(value.x) || !std::isfinite(value.y) ||
			!std::isfinite(value.z))
		{
			LOG_WARN("Ignoring invalid Mesh color");
			return;
		}

		const glm::vec3 clampedValue(
			std::clamp(value.x, 0.0f, 1.0f),
			std::clamp(value.y, 0.0f, 1.0f),
			std::clamp(value.z, 0.0f, 1.0f));
		if (color.x != clampedValue.x || color.y != clampedValue.y ||
			color.z != clampedValue.z)
		{
			color = clampedValue;
			MarkDirty();
		}
	}

	void MeshComponent::PrepareRender()
	{
		if (!Renderer::GetContext())
			return;

		const std::uint64_t currentGeneration = Renderer::GetContextGeneration();
		if (meshInitialized && contextGeneration == currentGeneration)
			return;

		static GLfloat vertices[] = {
			// +X
			 0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
			 0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
			 0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
			 0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
			// -X
			-0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
			-0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
			-0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
			-0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
			// +Y
			-0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
			 0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
			 0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
			-0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
			// -Y
			-0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
			 0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
			 0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
			-0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
			// +Z
			-0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
			 0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
			 0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
			-0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
			// -Z
			 0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
			-0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
			-0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
			 0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f
		};
		static GLuint indices[] = {
			 0,  1,  2,  0,  2,  3,
			 4,  5,  6,  4,  6,  7,
			 8,  9, 10,  8, 10, 11,
			12, 13, 14, 12, 14, 15,
			16, 17, 18, 16, 18, 19,
			20, 21, 22, 20, 22, 23
		};

		vao.Create();
		vao.Bind();
		vbo.Create(vertices, sizeof(vertices));
		ebo.Create(indices, sizeof(indices));
		vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, 6 * sizeof(GLfloat), nullptr);
		vao.LinkAttrib(vbo, 1, 3, GL_FLOAT, 6 * sizeof(GLfloat),
			reinterpret_cast<void*>(3 * sizeof(GLfloat)));
		vao.Unbind();
		vbo.Unbind();
		ebo.Unbind();
		contextGeneration = currentGeneration;
		meshInitialized = true;
	}

	void MeshComponent::SetOpacity(float value)
	{
		if (!std::isfinite(value))
		{
			LOG_WARN("Ignoring invalid Mesh opacity");
			return;
		}

		const float clampedValue = std::clamp(value, 0.0f, 1.0f);
		if (opacity != clampedValue)
		{
			opacity = clampedValue;
			MarkDirty();
		}
	}

	void MeshComponent::Render(const glm::mat4& viewProjection,
		const glm::mat4& worldTransform)
	{
		const GameObject* gameObject = GetGameObject();
		const Scene* scene = gameObject ? gameObject->GetScene() : nullptr;
		if (!scene || scene->GetMode() == SceneMode::TwoD ||
			glIsEnabled(GL_DEPTH_TEST) != GL_TRUE || opacity <= 0.0f)
			return;

		PrepareRender();
		if (!meshInitialized || Renderer::GetMeshShader().GetID() == 0)
			return;

		Shader& shader = Renderer::GetMeshShader();
		shader.Activate();
		const GLint viewProjectionLocation =
			glGetUniformLocation(shader.GetID(), "viewProjection");
		const GLint modelLocation = glGetUniformLocation(shader.GetID(), "model");
		const GLint normalTransformLocation =
			glGetUniformLocation(shader.GetID(), "normalTransform");
		const GLint baseColorLocation = glGetUniformLocation(shader.GetID(), "baseColor");
		const GLint opacityLocation = glGetUniformLocation(shader.GetID(), "opacity");
		const glm::mat3 modelMatrix(worldTransform);
		const float determinant = glm::determinant(modelMatrix);
		const glm::mat3 normalTransform =
			std::isfinite(determinant) && std::abs(determinant) > 1e-8f
				? glm::transpose(glm::inverse(modelMatrix))
				: glm::mat3(1.0f);
		glUniformMatrix4fv(viewProjectionLocation, 1, GL_FALSE,
			glm::value_ptr(viewProjection));
		glUniformMatrix4fv(modelLocation, 1, GL_FALSE,
			glm::value_ptr(worldTransform));
		glUniformMatrix3fv(normalTransformLocation, 1, GL_FALSE,
			glm::value_ptr(normalTransform));
		glUniform3fv(baseColorLocation, 1, glm::value_ptr(color));
		glUniform1f(opacityLocation, opacity);

		const GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE);
		const GLboolean blendEnabled = glIsEnabled(GL_BLEND);
		GLboolean depthWriteEnabled = GL_TRUE;
		GLint cullMode = GL_BACK;
		glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWriteEnabled);
		glGetIntegerv(GL_CULL_FACE_MODE, &cullMode);
		const bool isTransparent = opacity < 1.0f;
		if (isTransparent)
		{
			glEnable(GL_BLEND);
			glDepthMask(GL_FALSE);
			glEnable(GL_CULL_FACE);
		}
		else
		{
			glDisable(GL_CULL_FACE);
		}

		const auto drawCube = [&]()
		{
			vao.Bind();
			if (!glad_glBindVertexArray || !glad_glGenVertexArrays ||
				!glad_glDeleteVertexArrays)
			{
				vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, 6 * sizeof(GLfloat), nullptr);
				vao.LinkAttrib(vbo, 1, 3, GL_FLOAT, 6 * sizeof(GLfloat),
					reinterpret_cast<void*>(3 * sizeof(GLfloat)));
				ebo.Bind();
			}
			glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, nullptr);
			vao.Unbind();
		};
		if (isTransparent)
		{
			glCullFace(GL_FRONT);
			drawCube();
			glCullFace(GL_BACK);
			drawCube();
		}
		else
			drawCube();
		glUseProgram(0);

		glDepthMask(depthWriteEnabled);
		glCullFace(static_cast<GLenum>(cullMode));
		if (cullingEnabled)
			glEnable(GL_CULL_FACE);
		else
			glDisable(GL_CULL_FACE);
		if (blendEnabled)
			glEnable(GL_BLEND);
		else
			glDisable(GL_BLEND);
	}
}
