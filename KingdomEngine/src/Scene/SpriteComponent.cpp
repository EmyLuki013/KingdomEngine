#include "KingdomEngine/Scene/SpriteComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"
#include "KingdomEngine/Renderer/Renderer.h"
#include "KingdomEngine/Renderer/OpenGL/Sprite.h"
#include "KingdomEngine/Renderer/OpenGL/TextureManager.h"

#include <algorithm>
#include <filesystem>
#include <cmath>
#include <limits>
#include <glm/gtc/matrix_transform.hpp>

namespace KE
{
	SpriteComponent::SpriteComponent(GameObject* gameObject)
		: Component(gameObject)
		, pixelsPerUnit(100.0f)
		, flipX(false)
		, flipY(false)
		, spriteSheetEnabled(false)
		, spriteSheetFrameCount(1)
		, spriteSheetStartFrame(0)
		, spriteSheetFrameWidth(0)
		, spriteSheetFrameHeight(0)
		, spriteSheetFramesPerSecond(12.0f)
		, spriteSheetElapsedTime(0.0f)
		, currentSpriteSheetFrame(0)
		, invalidSpriteSheetConfigurationLogged(false)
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
		currentSpriteSheetFrame = spriteSheetStartFrame;
		spriteSheetElapsedTime = 0.0f;
		invalidSpriteSheetConfigurationLogged = false;
		texturePath = value;
		MarkDirty();
	}

	glm::vec2 SpriteComponent::GetSpriteSize() const
	{
		if (!texture || pixelsPerUnit <= 0.0f)
			return glm::vec2(0.0f);
		if (spriteSheetEnabled && !IsSpriteSheetConfigurationValid())
			return glm::vec2(0.0f);
		return glm::vec2(
			static_cast<float>(spriteSheetEnabled ? spriteSheetFrameWidth : texture->GetWidth()) /
				pixelsPerUnit,
			static_cast<float>(spriteSheetEnabled ? spriteSheetFrameHeight : texture->GetHeight()) /
				pixelsPerUnit);
	}

	int SpriteComponent::GetTextureWidth() const
	{
		return texture ? texture->GetWidth() : 0;
	}

	int SpriteComponent::GetTextureHeight() const
	{
		return texture ? texture->GetHeight() : 0;
	}

	void SpriteComponent::SetPixelsPerUnit(float value)
	{
		if (!std::isfinite(value) || value <= 0.0f)
		{
			LOG_WARN("Ignoring invalid Sprite pixels per unit value");
			return;
		}
		if (pixelsPerUnit == value)
			return;

		pixelsPerUnit = value;
		MarkDirty();
	}

	void SpriteComponent::SetFlippedHorizontally(bool value)
	{
		if (flipX == value)
			return;

		flipX = value;
		MarkDirty();
	}

	void SpriteComponent::SetFlippedVertically(bool value)
	{
		if (flipY == value)
			return;

		flipY = value;
		MarkDirty();
	}

	void SpriteComponent::SetSpriteSheetEnabled(bool value)
	{
		if (spriteSheetEnabled == value)
			return;

		spriteSheetEnabled = value;
		spriteSheetElapsedTime = 0.0f;
		currentSpriteSheetFrame = spriteSheetStartFrame;
		invalidSpriteSheetConfigurationLogged = false;
		if (value && texture && (spriteSheetFrameWidth <= 0 || spriteSheetFrameHeight <= 0))
		{
			spriteSheetFrameWidth = texture->GetWidth();
			spriteSheetFrameHeight = texture->GetHeight();
		}
		MarkDirty();
	}

	void SpriteComponent::SetSpriteSheetFrameCount(int value)
	{
		if (value < 1 || value > 100000)
		{
			LOG_WARN("Ignoring invalid Sprite Sheet frame count");
			return;
		}
		if (spriteSheetFrameCount == value)
			return;

		spriteSheetFrameCount = value;
		currentSpriteSheetFrame = spriteSheetStartFrame;
		spriteSheetElapsedTime = 0.0f;
		invalidSpriteSheetConfigurationLogged = false;
		MarkDirty();
	}

	void SpriteComponent::SetSpriteSheetStartFrame(int value)
	{
		if (value < 0 || value > 100000)
		{
			LOG_WARN("Ignoring invalid Sprite Sheet start frame");
			return;
		}
		if (spriteSheetStartFrame == value)
			return;

		spriteSheetStartFrame = value;
		currentSpriteSheetFrame = value;
		spriteSheetElapsedTime = 0.0f;
		invalidSpriteSheetConfigurationLogged = false;
		MarkDirty();
	}

	void SpriteComponent::SetSpriteSheetFrameWidth(int value)
	{
		if (value < 1 || value > 100000)
		{
			LOG_WARN("Ignoring invalid Sprite Sheet frame width");
			return;
		}
		if (spriteSheetFrameWidth == value)
			return;

		spriteSheetFrameWidth = value;
		invalidSpriteSheetConfigurationLogged = false;
		MarkDirty();
	}

	void SpriteComponent::SetSpriteSheetFrameHeight(int value)
	{
		if (value < 1 || value > 100000)
		{
			LOG_WARN("Ignoring invalid Sprite Sheet frame height");
			return;
		}
		if (spriteSheetFrameHeight == value)
			return;

		spriteSheetFrameHeight = value;
		invalidSpriteSheetConfigurationLogged = false;
		MarkDirty();
	}

	void SpriteComponent::SetSpriteSheetFramesPerSecond(float value)
	{
		if (!std::isfinite(value) || value <= 0.0f || value > 240.0f)
		{
			LOG_WARN("Ignoring invalid Sprite Sheet frame rate");
			return;
		}
		if (spriteSheetFramesPerSecond == value)
			return;

		spriteSheetFramesPerSecond = value;
		spriteSheetElapsedTime = 0.0f;
		MarkDirty();
	}

	int SpriteComponent::GetSpriteSheetFrameCapacity() const
	{
		if (!texture || spriteSheetFrameWidth <= 0 || spriteSheetFrameHeight <= 0)
			return 0;

		const int columns = texture->GetWidth() / spriteSheetFrameWidth;
		const int rows = texture->GetHeight() / spriteSheetFrameHeight;
		if (columns <= 0 || rows <= 0)
			return 0;
		const long long capacity = static_cast<long long>(columns) * rows;
		return static_cast<int>(std::min<long long>(
			capacity, std::numeric_limits<int>::max()));
	}

	bool SpriteComponent::IsSpriteSheetConfigurationValid() const
	{
		return !spriteSheetEnabled ||
			(texture && spriteSheetFrameCount > 0 &&
				spriteSheetStartFrame >= 0 &&
				spriteSheetFrameWidth > 0 && spriteSheetFrameHeight > 0 &&
				spriteSheetFrameWidth <= texture->GetWidth() &&
				spriteSheetFrameHeight <= texture->GetHeight() &&
				spriteSheetStartFrame < GetSpriteSheetFrameCapacity() &&
				spriteSheetFrameCount <=
					GetSpriteSheetFrameCapacity() - spriteSheetStartFrame &&
				std::isfinite(spriteSheetFramesPerSecond) &&
				spriteSheetFramesPerSecond > 0.0f);
	}

	void SpriteComponent::Update(float deltaTime)
	{
		if (!spriteSheetEnabled || spriteSheetFrameCount <= 1 ||
			!IsSpriteSheetConfigurationValid() ||
			!std::isfinite(deltaTime) || deltaTime <= 0.0f)
			return;

		const double elapsed = static_cast<double>(spriteSheetElapsedTime) + deltaTime;
		const double frameDuration = 1.0 / spriteSheetFramesPerSecond;
		const double framesElapsed = std::floor(elapsed / frameDuration);
		spriteSheetElapsedTime = static_cast<float>(std::fmod(elapsed, frameDuration));
		const int framesToAdvance = static_cast<int>(
			std::fmod(framesElapsed, spriteSheetFrameCount));
		const int animationFrame = currentSpriteSheetFrame - spriteSheetStartFrame;
		currentSpriteSheetFrame = spriteSheetStartFrame +
			(animationFrame + framesToAdvance) % spriteSheetFrameCount;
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

		if (spriteSheetEnabled && (spriteSheetFrameWidth <= 0 ||
			spriteSheetFrameHeight <= 0))
		{
			spriteSheetFrameWidth = texture->GetWidth();
			spriteSheetFrameHeight = texture->GetHeight();
			MarkDirty();
		}
		if (spriteSheetEnabled && !IsSpriteSheetConfigurationValid())
		{
			if (!invalidSpriteSheetConfigurationLogged)
				LOG_ERROR("Sprite Sheet settings do not fit the texture: " + normalizedPath);
			invalidSpriteSheetConfigurationLogged = true;
			return;
		}
		invalidSpriteSheetConfigurationLogged = false;

		if (!sprite)
			sprite.reset(new Sprite());
		sprite->SetTexture(texture);
	}

	void SpriteComponent::Render(const glm::mat4& viewProjection, const glm::mat4& worldTransform)
	{
		if (!sprite || !texture || texture->GetID() == 0)
			return;
		if (spriteSheetEnabled && !IsSpriteSheetConfigurationValid())
			return;

		const glm::vec2 spriteSize = GetSpriteSize();
		const glm::vec3 size(spriteSize.x, spriteSize.y, 1.0f);
		const glm::mat4 modelTransform = viewProjection * worldTransform *
			glm::scale(glm::mat4(1.0f), size);
		glm::vec4 textureRect(0.0f, 0.0f, 1.0f, 1.0f);
		if (spriteSheetEnabled)
		{
			const int columns = texture->GetWidth() / spriteSheetFrameWidth;
			const int frameColumn = currentSpriteSheetFrame % columns;
			const int frameRow = currentSpriteSheetFrame / columns;
			const float u = static_cast<float>(frameColumn * spriteSheetFrameWidth) /
				static_cast<float>(texture->GetWidth());
			const float v = 1.0f -
				static_cast<float>((frameRow + 1) * spriteSheetFrameHeight) /
				static_cast<float>(texture->GetHeight());
			textureRect = glm::vec4(
				u, v,
				static_cast<float>(spriteSheetFrameWidth) /
					static_cast<float>(texture->GetWidth()),
				static_cast<float>(spriteSheetFrameHeight) /
					static_cast<float>(texture->GetHeight()));
		}
		if (flipX)
		{
			textureRect.x += textureRect.z;
			textureRect.z = -textureRect.z;
		}
		if (flipY)
		{
			textureRect.y += textureRect.w;
			textureRect.w = -textureRect.w;
		}
		sprite->Draw(modelTransform, textureRect);
	}
}
