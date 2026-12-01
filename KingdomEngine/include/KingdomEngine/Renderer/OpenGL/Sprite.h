#ifndef SPRITE_H
#define SPRITE_H

#include <string>
#include <cstdint>
#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "KingdomEngine/Renderer/Renderer.h"
#include "KingdomEngine/Renderer/OpenGL/Shader.h"
#include "KingdomEngine/Renderer/OpenGL/Texture.h"
#include "KingdomEngine/Renderer/OpenGL/VAO.h"
#include "KingdomEngine/Renderer/OpenGL/VBO.h"
#include "KingdomEngine/Renderer/OpenGL/EBO.h"

namespace KE
{
	class Sprite
	{
	public:
		Sprite();
		~Sprite();

        bool LoadTexture(const std::string& texturePath);
        void SetTexture(const std::shared_ptr<Texture>& sharedTexture);
		void Draw();
		void Draw(const glm::mat4& modelTransform);
		void Draw(const glm::mat4& modelTransform, const glm::vec4& textureRect);
		void Delete();
		void SetPosition(float x, float y);
		void SetScale(float scaleX, float scaleY);
		void SetRotation(float degrees);
		
		GLuint GetTextureID() const { return texture ? texture->GetID() : 0; }

	private:
		VAO vao;
		VBO vbo;
		EBO ebo;
		std::shared_ptr<Texture> texture;
		bool ownsTexture;
		std::uint64_t contextGeneration;
		Shader& shader;
		glm::mat4 transform;
		glm::vec2 position;
		glm::vec2 scale;
		float rotationDegrees;

		void Initialize();
	};
}

#endif
