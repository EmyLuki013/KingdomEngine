#include "KingdomEngine/Scene/Camera2DComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"
#include "KingdomEngine/Scene/Transform.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

namespace KE
{
	Camera2DComponent::Camera2DComponent(GameObject* gameObject)
		: Component(gameObject)
		, current(false)
		, zoom(1.0f)
	{
	}

	void Camera2DComponent::SetCurrent(bool value)
	{
		if (Scene* scene = GetGameObject() ? GetGameObject()->GetScene() : nullptr)
		{
			if (value)
				scene->SetCurrentCamera(this);
			else if (current)
				scene->SetCurrentCamera(nullptr);
			return;
		}

		if (current != value)
		{
			current = value;
			MarkDirty();
		}
	}

	void Camera2DComponent::SetZoom(float value)
	{
		if (!std::isfinite(value))
		{
			LOG_WARN("Ignoring non-finite Camera2D zoom");
			return;
		}

		value = std::clamp(value, 0.05f, 50.0f);
		if (zoom == value)
			return;

		zoom = value;
		MarkDirty();
	}

	glm::mat4 Camera2DComponent::GetViewMatrix() const
	{
		std::vector<const GameObject*> hierarchy;
		for (const GameObject* object = GetGameObject(); object;
			object = object->GetParent())
		{
			hierarchy.push_back(object);
		}

		glm::mat4 worldTransform(1.0f);
		float worldRotation = 0.0f;
		for (auto it = hierarchy.rbegin(); it != hierarchy.rend(); ++it)
		{
			const Transform& transform = (*it)->GetTransform();
			if (transform.IsEnabled())
			{
				worldTransform *= transform.GetLocalMatrix();
				worldRotation += glm::radians(transform.rotation.z);
			}
		}

		const glm::vec3 worldPosition(worldTransform[3]);
		const glm::mat4 rotation = glm::rotate(
			glm::mat4(1.0f), -worldRotation, glm::vec3(0.0f, 0.0f, 1.0f));
		const glm::mat4 translation = glm::translate(
			glm::mat4(1.0f), -worldPosition);
		return rotation * translation;
	}
}
