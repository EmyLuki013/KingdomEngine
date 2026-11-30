#pragma once

#include "KingdomEngine/Renderer/OpenGL/Texture.h"

#include <filesystem>
#include <memory>

namespace KE
{
	class TextureManager
	{
	public:
		static std::shared_ptr<Texture> GetTexture(const std::filesystem::path& path);
		static void Invalidate(const std::filesystem::path& path);
		static void OnContextLost();
		static void Clear();
	};
}
