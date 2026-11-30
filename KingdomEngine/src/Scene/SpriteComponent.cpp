#include "KingdomEngine/Scene/SpriteComponent.h"

#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"
#include "KingdomEngine/Renderer/Renderer.h"
#include "KingdomEngine/Renderer/OpenGL/Sprite.h"
#include "KingdomEngine/Renderer/OpenGL/TextureManager.h"

#include <filesystem>

namespace KE
{
	SpriteComponent::SpriteComponent(GameObject* gameObject)
		: Component(gameObject)
	{
	}

	SpriteComponent::~SpriteComponent() = default;

	void SpriteComponent::SetTexturePath(const std::string& value)
	{
		const bool changed = texturePath != value;
		if (!changed)
			return;

		sprite.reset();
		texture.reset();
		resolvedTexturePath.clear();
		texturePath = value;
		MarkDirty();
	}

	void SpriteComponent::PrepareRender()
	{
		if (texturePath.empty())
		{
			sprite.reset();
			texture.reset();
			resolvedTexturePath.clear();
			return;
		}

		std::filesystem::path resolvedPath(texturePath);
		if (resolvedPath.is_relative())
		{
			const GameObject* gameObject = GetGameObject();
			const Scene* scene = gameObject ? gameObject->GetScene() : nullptr;
			if (scene && !scene->GetAssetRoot().empty())
				resolvedPath = scene->GetAssetRoot() / resolvedPath;
		}

		resolvedPath = resolvedPath.lexically_normal();
		const std::string normalizedPath = resolvedPath.string();
		if (resolvedTexturePath != normalizedPath)
		{
			sprite.reset();
			texture.reset();
			resolvedTexturePath = normalizedPath;
		}

		if (!texture || texture->GetID() == 0)
			texture = TextureManager::GetTexture(resolvedPath);
		if (!texture || texture->GetID() == 0)
			return;

		if (!sprite)
			sprite.reset(new Sprite());
		sprite->SetTexture(texture);
	}

	void SpriteComponent::Render(const glm::mat4& viewProjection, const glm::mat4& worldTransform)
	{
		if (!sprite || !texture || texture->GetID() == 0)
			return;

		sprite->Draw(viewProjection * worldTransform);
	}
}
