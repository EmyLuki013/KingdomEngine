#pragma once

#include "KingdomEngine/Scene/Component.h"

#include <memory>
#include <string>

namespace KE
{
	class Sprite;
	class Texture;

	class SpriteComponent : public Component
	{
	public:
		explicit SpriteComponent(GameObject* gameObject);
		~SpriteComponent() override;

		const std::string& GetTexturePath() const { return texturePath; }
		void SetTexturePath(const std::string& value);
		void PrepareRender() override;
		void Render(const glm::mat4& viewProjection, const glm::mat4& worldTransform) override;

	private:
		std::string texturePath;
		std::string resolvedTexturePath;
		std::shared_ptr<Texture> texture;
		std::unique_ptr<Sprite> sprite;
		bool renderPathLogged;
		bool renderTimingLogged;
	};
}
