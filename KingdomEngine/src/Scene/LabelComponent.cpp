#include "KingdomEngine/Scene/LabelComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Renderer/OpenGL/Sprite.h"
#include "KingdomEngine/Renderer/OpenGL/Texture.h"
#include "KingdomEngine/Renderer/Renderer.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"

#include <SDL/SDL.h>
#include <SDL/SDL_ttf.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <vector>

namespace KE
{
	namespace
	{
		std::filesystem::path GetDefaultFontPath()
		{
			char* executableBasePath = SDL_GetBasePath();
			if (!executableBasePath)
			{
				LOG_ERROR("Could not determine the executable path for the default Label font: " +
					std::string(SDL_GetError()));
				return {};
			}

			const std::filesystem::path executableDirectory(executableBasePath);
			SDL_free(executableBasePath);

			const std::filesystem::path localFont =
				executableDirectory / "resources" / "fonts" / "Roboto-Regular.ttf";
			std::error_code error;
			if (std::filesystem::is_regular_file(localFont, error) && !error)
				return localFont.lexically_normal();

			return (executableDirectory / ".." / "resources" / "fonts" / "Roboto-Regular.ttf")
				.lexically_normal();
		}
	}

	LabelComponent::LabelComponent(GameObject* gameObject)
		: Component(gameObject)
		, text("Label")
		, fontPath()
		, fontSize(48)
		, color(1.0f)
		, font(nullptr)
		, loadedFontSize(0)
		, renderDirty(true)
		, contextGeneration(0)
		, textureAspectRatio(1.0f)
	{
	}

	LabelComponent::~LabelComponent()
	{
		ClearRenderedText();
		ReleaseFont();
	}

	void LabelComponent::SetText(const std::string& value)
	{
		if (text == value)
			return;

		text = value;
		renderDirty = true;
		MarkDirty();
	}

	void LabelComponent::SetFontPath(const std::string& value)
	{
		if (fontPath == value)
			return;

		fontPath = value;
		ReleaseFont();
		renderDirty = true;
		MarkDirty();
	}

	void LabelComponent::SetFontSize(int value)
	{
		if (value < 1 || value > 512)
		{
			LOG_WARN("Label font size must be between 1 and 512");
			return;
		}
		if (fontSize == value)
			return;

		fontSize = value;
		ReleaseFont();
		renderDirty = true;
		MarkDirty();
	}

	void LabelComponent::SetColor(const glm::vec4& value)
	{
		if (!std::isfinite(value.x) || !std::isfinite(value.y) ||
			!std::isfinite(value.z) || !std::isfinite(value.w) ||
			value.x < 0.0f || value.x > 1.0f ||
			value.y < 0.0f || value.y > 1.0f ||
			value.z < 0.0f || value.z > 1.0f ||
			value.w < 0.0f || value.w > 1.0f)
		{
			LOG_WARN("Label color channels must be between 0 and 1");
			return;
		}
		if (color.x == value.x && color.y == value.y &&
			color.z == value.z && color.w == value.w)
			return;

		color = value;
		renderDirty = true;
		MarkDirty();
	}

	std::string LabelComponent::ResolveFontPath() const
	{
		if (fontPath.empty())
			return GetDefaultFontPath().string();

		std::filesystem::path resolvedPath(fontPath);
		if (resolvedPath.is_relative())
		{
			const GameObject* gameObject = GetGameObject();
			const Scene* scene = gameObject ? gameObject->GetScene() : nullptr;
			if (scene && !scene->GetAssetRoot().empty())
				resolvedPath = scene->GetAssetRoot() / resolvedPath;
			else
			{
				std::error_code error;
				resolvedPath = std::filesystem::absolute(resolvedPath, error);
				if (error)
				{
					LOG_ERROR("Could not resolve Label font path: " + error.message());
					return {};
				}
			}
		}

		return resolvedPath.lexically_normal().string();
	}

	bool LabelComponent::LoadFont()
	{
		if (TTF_WasInit() == 0)
		{
			LOG_ERROR("SDL_ttf is not initialized; cannot render Label text");
			return false;
		}

		const std::string resolvedPath = ResolveFontPath();
		if (resolvedPath.empty())
			return false;
		if (font && loadedFontPath == resolvedPath && loadedFontSize == fontSize)
			return true;

		ReleaseFont();
		font = TTF_OpenFont(resolvedPath.c_str(), fontSize);
		if (!font)
		{
			LOG_ERROR("Could not load Label font '" + resolvedPath + "': " + TTF_GetError());
			return false;
		}

		loadedFontPath = resolvedPath;
		loadedFontSize = fontSize;
		return true;
	}

	void LabelComponent::ReleaseFont()
	{
		if (font)
			TTF_CloseFont(font);
		font = nullptr;
		loadedFontPath.clear();
		loadedFontSize = 0;
	}

	void LabelComponent::ClearRenderedText()
	{
		if (sprite)
			sprite->SetTexture(std::shared_ptr<Texture>());
		if (texture)
			texture->Delete();
		texture.reset();
		textureAspectRatio = 1.0f;
	}

	void LabelComponent::PrepareRender()
	{
		const std::uint64_t currentContextGeneration = Renderer::GetContextGeneration();
		if (!renderDirty && contextGeneration == currentContextGeneration)
			return;

		ClearRenderedText();
		if (text.empty())
		{
			renderDirty = false;
			contextGeneration = currentContextGeneration;
			return;
		}
		if (!Renderer::GetContext())
			return;
		if (!LoadFont())
		{
			renderDirty = false;
			contextGeneration = currentContextGeneration;
			return;
		}

		const SDL_Color textColor = {
			static_cast<Uint8>(std::clamp(color.r, 0.0f, 1.0f) * 255.0f),
			static_cast<Uint8>(std::clamp(color.g, 0.0f, 1.0f) * 255.0f),
			static_cast<Uint8>(std::clamp(color.b, 0.0f, 1.0f) * 255.0f),
			static_cast<Uint8>(std::clamp(color.a, 0.0f, 1.0f) * 255.0f)
		};
		SDL_Surface* renderedSurface = TTF_RenderUTF8_Blended(font, text.c_str(), textColor);
		if (!renderedSurface)
		{
			LOG_ERROR("Could not render Label text: " + std::string(TTF_GetError()));
			renderDirty = false;
			contextGeneration = currentContextGeneration;
			return;
		}

		SDL_Surface* rgbaSurface = SDL_ConvertSurfaceFormat(renderedSurface, SDL_PIXELFORMAT_RGBA32, 0);
		SDL_FreeSurface(renderedSurface);
		if (!rgbaSurface)
		{
			LOG_ERROR("Could not convert Label surface to RGBA: " + std::string(SDL_GetError()));
			renderDirty = false;
			contextGeneration = currentContextGeneration;
			return;
		}

		const int width = rgbaSurface->w;
		const int height = rgbaSurface->h;
		const std::size_t rowSize = static_cast<std::size_t>(width) * 4;
		if (width <= 0 || height <= 0 || !rgbaSurface->pixels ||
			static_cast<std::size_t>(rgbaSurface->pitch) < rowSize)
		{
			SDL_FreeSurface(rgbaSurface);
			LOG_ERROR("SDL_ttf returned a Label surface with invalid dimensions or pixels");
			renderDirty = false;
			contextGeneration = currentContextGeneration;
			return;
		}

		std::vector<unsigned char> pixels(rowSize * static_cast<std::size_t>(height));
		const unsigned char* source = static_cast<const unsigned char*>(rgbaSurface->pixels);
		for (int row = 0; row < height; ++row)
		{
			const unsigned char* sourceRow = source +
				static_cast<std::size_t>(row) * static_cast<std::size_t>(rgbaSurface->pitch);
			unsigned char* destinationRow = pixels.data() +
				static_cast<std::size_t>(height - row - 1) * rowSize;
			std::copy(sourceRow, sourceRow + rowSize, destinationRow);
		}
		SDL_FreeSurface(rgbaSurface);

		std::shared_ptr<Texture> newTexture = std::make_shared<Texture>();
		if (!newTexture->LoadTextureFromRGBA(pixels.data(), width, height, 0))
		{
			renderDirty = false;
			contextGeneration = currentContextGeneration;
			return;
		}

		std::shared_ptr<Texture> previousTexture = texture;
		texture = std::move(newTexture);
		if (!sprite)
			sprite.reset(new Sprite());
		sprite->SetTexture(texture);
		if (previousTexture)
			previousTexture->Delete();

		textureAspectRatio = static_cast<float>(width) / static_cast<float>(height);
		renderDirty = false;
		contextGeneration = currentContextGeneration;
	}

	void LabelComponent::Render(const glm::mat4& viewProjection, const glm::mat4& worldTransform)
	{
		if (!sprite || !texture || texture->GetID() == 0)
			return;

		const glm::mat4 textScale = glm::scale(glm::mat4(1.0f),
			glm::vec3(textureAspectRatio, 1.0f, 1.0f));
		sprite->Draw(viewProjection * worldTransform * textScale);
	}
}
