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
		glm::vec2 GetSpriteSize() const;
		int GetTextureWidth() const;
		int GetTextureHeight() const;
		float GetPixelsPerUnit() const { return pixelsPerUnit; }
		void SetPixelsPerUnit(float value);
		bool IsFlippedHorizontally() const { return flipX; }
		void SetFlippedHorizontally(bool value);
		bool IsFlippedVertically() const { return flipY; }
		void SetFlippedVertically(bool value);
		bool IsSpriteSheetEnabled() const { return spriteSheetEnabled; }
		void SetSpriteSheetEnabled(bool value);
		int GetSpriteSheetFrameCount() const { return spriteSheetFrameCount; }
		void SetSpriteSheetFrameCount(int value);
		int GetSpriteSheetStartFrame() const { return spriteSheetStartFrame; }
		void SetSpriteSheetStartFrame(int value);
		int GetSpriteSheetFrameWidth() const { return spriteSheetFrameWidth; }
		void SetSpriteSheetFrameWidth(int value);
		int GetSpriteSheetFrameHeight() const { return spriteSheetFrameHeight; }
		void SetSpriteSheetFrameHeight(int value);
		float GetSpriteSheetFramesPerSecond() const { return spriteSheetFramesPerSecond; }
		void SetSpriteSheetFramesPerSecond(float value);
		int GetSpriteSheetFrameCapacity() const;
		bool IsSpriteSheetConfigurationValid() const;
		void Update(float deltaTime) override;
		void PrepareRender() override;
		void Render(const glm::mat4& viewProjection, const glm::mat4& worldTransform) override;

	private:
		std::string texturePath;
		std::string resolvedTexturePath;
		float pixelsPerUnit;
		bool flipX;
		bool flipY;
		bool spriteSheetEnabled;
		int spriteSheetFrameCount;
		int spriteSheetStartFrame;
		int spriteSheetFrameWidth;
		int spriteSheetFrameHeight;
		float spriteSheetFramesPerSecond;
		float spriteSheetElapsedTime;
		int currentSpriteSheetFrame;
		bool invalidSpriteSheetConfigurationLogged;
		std::shared_ptr<Texture> texture;
		std::unique_ptr<Sprite> sprite;
	};
}
