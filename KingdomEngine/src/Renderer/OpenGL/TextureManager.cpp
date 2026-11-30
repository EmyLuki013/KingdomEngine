#include "KingdomEngine/Renderer/OpenGL/TextureManager.h"

#include "KingdomEngine/Renderer/Renderer.h"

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
			entry.loadAttempted = true;
			entry.texture->LoadTexture(normalizedPath.string(), "diffuse", 0, GL_UNSIGNED_BYTE);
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
