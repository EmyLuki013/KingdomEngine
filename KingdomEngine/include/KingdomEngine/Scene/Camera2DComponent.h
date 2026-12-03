#pragma once

#include "KingdomEngine/Scene/Component.h"

namespace KE
{
	class Scene;

	class Camera2DComponent : public Component
	{
	public:
		explicit Camera2DComponent(GameObject* gameObject);

		bool IsCurrent() const { return current; }
		void SetCurrent(bool value);
		float GetZoom() const { return zoom; }
		void SetZoom(float value);
		glm::mat4 GetViewMatrix() const;

	private:
		friend class Scene;
		void SetCurrentUnchecked(bool value) { current = value; }

		bool current;
		float zoom;
	};
}
