#include "KingdomEngine/Scene/SpriteComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Core/Application.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"
#include "KingdomEngine/Renderer/Renderer.h"
#include "KingdomEngine/Renderer/OpenGL/Sprite.h"
#include "KingdomEngine/Renderer/OpenGL/TextureManager.h"

#include <chrono>
#include <filesystem>

namespace KE
{
	SpriteComponent::SpriteComponent(GameObject* gameObject)
		: Component(gameObject)
		, renderPathLogged(false)
		, renderTimingLogged(false)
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
		renderPathLogged = false;
		renderTimingLogged = false;
		LOG_INFO("SpriteComponent texture path changed to: '" + texturePath + "'");
		if (Application* application = Application::GetInstance())
			application->RequestFrameDiagnostics();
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
			renderPathLogged = false;
			renderTimingLogged = false;
		}

		if (!renderPathLogged)
		{
			LOG_INFO("SpriteComponent preparing texture before scene render: configured='" + texturePath +
				"', resolved='" + normalizedPath +
				"', context_active=" + std::to_string(Renderer::GetContext() != nullptr) +
				", context_generation=" + std::to_string(Renderer::GetContextGeneration()));
			renderPathLogged = true;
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

		const auto renderStart = std::chrono::steady_clock::now();
		sprite->Draw(viewProjection * worldTransform);

		if (!renderTimingLogged)
		{
			const double renderMilliseconds =
				std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - renderStart).count();
			LOG_INFO("SpriteComponent first draw completed: path='" +
				resolvedTexturePath + "', id=" +
				std::to_string(texture->GetID()) + ", size=" +
				std::to_string(texture->GetWidth()) + "x" +
				std::to_string(texture->GetHeight()) + ", elapsed_ms=" +
				std::to_string(renderMilliseconds));
			renderTimingLogged = true;
		}
	}
}
