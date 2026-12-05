#include "KingdomEngine/Scene/Camera3DComponent.h"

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
	Camera3DComponent::Camera3DComponent(GameObject* gameObject)
		: Component(gameObject)
		, current(false)
		, fieldOfView(60.0f)
		, nearClipPlane(0.01f)
		, farClipPlane(10000.0f)
	{
	}

	void Camera3DComponent::SetCurrent(bool value)
	{
		if (Scene* scene = GetGameObject() ? GetGameObject()->GetScene() : nullptr)
		{
			if (value)
				scene->SetCurrentCamera3D(this);
			else if (current)
				scene->SetCurrentCamera3D(nullptr);
			return;
		}

		if (current != value)
		{
			current = value;
			MarkDirty();
		}
	}

	void Camera3DComponent::SetFieldOfView(float value)
	{
		if (!std::isfinite(value))
		{
			LOG_WARN("Ignoring non-finite Camera3D field of view");
			return;
		}

		const float clampedValue = std::clamp(value, 1.0f, 179.0f);
		if (fieldOfView == clampedValue)
			return;
		fieldOfView = clampedValue;
		MarkDirty();
	}

	void Camera3DComponent::SetNearClipPlane(float value)
	{
		if (!std::isfinite(value))
		{
			LOG_WARN("Ignoring non-finite Camera3D near clip plane");
			return;
		}

		const float clampedValue = std::clamp(value, 0.001f, farClipPlane - 0.001f);
		if (nearClipPlane == clampedValue)
			return;
		nearClipPlane = clampedValue;
		MarkDirty();
	}

	void Camera3DComponent::SetFarClipPlane(float value)
	{
		if (!std::isfinite(value))
		{
			LOG_WARN("Ignoring non-finite Camera3D far clip plane");
			return;
		}

		const float clampedValue = std::clamp(
			value, nearClipPlane + 0.001f, 1000000.0f);
		if (farClipPlane == clampedValue)
			return;
		farClipPlane = clampedValue;
		MarkDirty();
	}

	glm::mat4 Camera3DComponent::GetViewMatrix() const
	{
		std::vector<const GameObject*> hierarchy;
		for (const GameObject* object = GetGameObject(); object;
			object = object->GetParent())
		{
			hierarchy.push_back(object);
		}

		glm::mat4 worldTransform(1.0f);
		glm::mat4 worldRotation(1.0f);
		for (auto it = hierarchy.rbegin(); it != hierarchy.rend(); ++it)
		{
			const Transform& transform = (*it)->GetTransform();
			if (!transform.IsEnabled())
				continue;

			worldTransform *= transform.GetLocalMatrix();
			worldRotation = glm::rotate(worldRotation,
				glm::radians(transform.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
			worldRotation = glm::rotate(worldRotation,
				glm::radians(transform.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
			worldRotation = glm::rotate(worldRotation,
				glm::radians(transform.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
		}

		const glm::vec3 position(worldTransform[3]);
		const glm::mat3 rotation(worldRotation);
		const glm::vec3 forward = glm::normalize(
			rotation * glm::vec3(0.0f, 0.0f, -1.0f));
		const glm::vec3 up = glm::normalize(
			rotation * glm::vec3(0.0f, 1.0f, 0.0f));
		return glm::lookAt(position, position + forward, up);
	}

	glm::mat4 Camera3DComponent::GetProjectionMatrix(float aspectRatio) const
	{
		if (!std::isfinite(aspectRatio) || aspectRatio <= 0.0f)
			aspectRatio = 1.0f;
		return glm::perspective(glm::radians(fieldOfView), aspectRatio,
			nearClipPlane, farClipPlane);
	}
}
