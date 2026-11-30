#include "KingdomEngine/Renderer/OpenGL/TextureManager.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Renderer/Renderer.h"

#include <chrono>
#include <system_error>
#include <unordered_map>

namespace KE
{
	namespace
	{
		struct TextureEntry
		{
			std::shared_ptr<Texture> texture;
			bool loadAttempted = false;
		};

		std::unordered_map<std::string, TextureEntry>& GetTextures()
		{
			static std::unordered_map<std::string, TextureEntry> textures;
			return textures;
		}

		std::filesystem::path NormalizePath(const std::filesystem::path& path)
		{
			std::error_code error;
			std::filesystem::path absolutePath = std::filesystem::absolute(path, error);
			if (error)
				absolutePath = path;
			return absolutePath.lexically_normal();
		}

		bool IsSameOrChildPath(const std::filesystem::path& path, const std::filesystem::path& root)
		{
			const std::filesystem::path relative = path.lexically_relative(root);
			return path == root || (!relative.empty() && !relative.is_absolute() && *relative.begin() != "..");
		}
	}

	std::shared_ptr<Texture> TextureManager::GetTexture(const std::filesystem::path& path)
	{
		if (path.empty())
			return {};

		const std::filesystem::path normalizedPath = NormalizePath(path);
		const std::string key = normalizedPath.generic_string();
		TextureEntry& entry = GetTextures()[key];
		if (!entry.texture)
			entry.texture = std::make_shared<Texture>();

		if (!entry.loadAttempted)
		{
			LOG_INFO("Texture cache miss: path='" + normalizedPath.string() +
				"', context_active=" + std::to_string(Renderer::GetContext() != nullptr) +
				", context_generation=" + std::to_string(Renderer::GetContextGeneration()));
			entry.loadAttempted = true;
			const auto loadStart = std::chrono::steady_clock::now();
			const bool loaded = entry.texture->LoadTexture(
				normalizedPath.string(), "diffuse", 0, GL_UNSIGNED_BYTE);
			const double loadMilliseconds =
				std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - loadStart).count();
			LOG_INFO("Texture cache load result: success=" + std::string(loaded ? "true" : "false") +
				", path='" + normalizedPath.string() + "', id=" +
				std::to_string(entry.texture->GetID()) + ", size=" +
				std::to_string(entry.texture->GetWidth()) + "x" +
				std::to_string(entry.texture->GetHeight()) + ", elapsed_ms=" +
				std::to_string(loadMilliseconds));
		}
		return entry.texture;
	}

	void TextureManager::Invalidate(const std::filesystem::path& path)
	{
		if (path.empty())
			return;

		const std::filesystem::path normalizedPath = NormalizePath(path);
		for (auto& item : GetTextures())
		{
			if (!IsSameOrChildPath(std::filesystem::path(item.first), normalizedPath))
				continue;

			item.second.texture->Delete();
			item.second.loadAttempted = false;
		}
	}

	void TextureManager::OnContextLost()
	{
		for (auto& item : GetTextures())
		{
			item.second.texture->Forget();
			item.second.loadAttempted = false;
		}
	}

	void TextureManager::Clear()
	{
		for (auto& item : GetTextures())
			item.second.texture->Delete();
		GetTextures().clear();
	}
}
