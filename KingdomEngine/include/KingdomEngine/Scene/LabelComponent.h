#pragma once

#include "KingdomEngine/Scene/Component.h"

#include <cstdint>
#include <memory>
#include <string>

struct TTF_Font;

namespace KE
{
	class Sprite;
	class Texture;

	class LabelComponent : public Component
	{
	public:
		explicit LabelComponent(GameObject* gameObject);
		~LabelComponent() override;

		const std::string& GetText() const { return text; }
		void SetText(const std::string& value);
		const std::string& GetFontPath() const { return fontPath; }
		void SetFontPath(const std::string& value);
		int GetFontSize() const { return fontSize; }
		void SetFontSize(int value);
		const glm::vec4& GetColor() const { return color; }
		void SetColor(const glm::vec4& value);

		void PrepareRender() override;
		void Render(const glm::mat4& viewProjection, const glm::mat4& worldTransform) override;

	private:
		std::string ResolveFontPath() const;
		bool LoadFont();
		void ReleaseFont();
		void ClearRenderedText();

		std::string text;
		std::string fontPath;
		int fontSize;
		glm::vec4 color;
		TTF_Font* font;
		std::string loadedFontPath;
		int loadedFontSize;
		std::shared_ptr<Texture> texture;
		std::unique_ptr<Sprite> sprite;
		bool renderDirty;
		std::uint64_t contextGeneration;
		float textureAspectRatio;
	};
}
