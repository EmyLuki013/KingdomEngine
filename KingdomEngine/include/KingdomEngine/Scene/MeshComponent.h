#pragma once

#include "KingdomEngine/Renderer/OpenGL/EBO.h"
#include "KingdomEngine/Renderer/OpenGL/VAO.h"
#include "KingdomEngine/Renderer/OpenGL/VBO.h"
#include "KingdomEngine/Scene/Component.h"

#include <cstdint>
#include <glm/glm.hpp>

namespace KE
{
	class MeshComponent : public Component
	{
	public:
		explicit MeshComponent(GameObject* gameObject);
		~MeshComponent() override;

		const glm::vec3& GetColor() const { return color; }
		void SetColor(const glm::vec3& value);
		float GetOpacity() const { return opacity; }
		void SetOpacity(float value);
		void PrepareRender() override;
		void Render(const glm::mat4& viewProjection,
			const glm::mat4& worldTransform) override;

	private:
		glm::vec3 color;
		float opacity;
		VAO vao;
		VBO vbo;
		EBO ebo;
		std::uint64_t contextGeneration;
		bool meshInitialized;
	};
}
