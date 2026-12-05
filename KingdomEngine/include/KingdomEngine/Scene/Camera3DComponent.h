#pragma once

#include "KingdomEngine/Scene/Component.h"

namespace KE
{
	class Scene;

	class Camera3DComponent : public Component
	{
	public:
		explicit Camera3DComponent(GameObject* gameObject);

		bool IsCurrent() const { return current; }
		void SetCurrent(bool value);
		float GetFieldOfView() const { return fieldOfView; }
		void SetFieldOfView(float value);
		float GetNearClipPlane() const { return nearClipPlane; }
		void SetNearClipPlane(float value);
		float GetFarClipPlane() const { return farClipPlane; }
		void SetFarClipPlane(float value);
		glm::mat4 GetViewMatrix() const;
		glm::mat4 GetProjectionMatrix(float aspectRatio) const;

	private:
		friend class Scene;
		void SetCurrentUnchecked(bool value) { current = value; }

		bool current;
		float fieldOfView;
		float nearClipPlane;
		float farClipPlane;
	};
}
