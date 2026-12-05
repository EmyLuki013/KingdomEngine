#include "KingdomEngine/Scene/MeshComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Renderer/Renderer.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>

namespace KE
{
	namespace
	{
		using VertexVec = std::vector<GLfloat>;
		using IndexVec = std::vector<GLuint>;

		// Resolução das primitivas (ajustável conforme a necessidade).
		constexpr int kSphereStacks = 24;
		constexpr int kSphereSectors = 48;
		constexpr int kCylinderSectors = 32;
		constexpr int kConeSectors = 32;
		constexpr int kCapsuleSectors = 24;
		constexpr int kCapsuleCapStacks = 12;
		constexpr int kPlaneSegments = 10;
		constexpr int kTorusTubularSegments = 32;
		constexpr int kTorusRadialSegments = 16;

		inline void AddVertex(VertexVec& verts, const glm::vec3& position,
			const glm::vec3& normal)
		{
			verts.push_back(position.x);
			verts.push_back(position.y);
			verts.push_back(position.z);
			verts.push_back(normal.x);
			verts.push_back(normal.y);
			verts.push_back(normal.z);
		}

		void BuildCube(VertexVec& verts, IndexVec& indices)
		{
			const GLfloat data[] = {
				// +X
				 0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
				 0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
				 0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
				 0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
				// -X
				-0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
				-0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
				-0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
				-0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
				// +Y
				-0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
				 0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
				 0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
				-0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
				// -Y
				-0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
				 0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
				 0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
				-0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
				// +Z
				-0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
				 0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
				 0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
				-0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
				// -Z
				 0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
				-0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
				-0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
				 0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f
			};
			const GLuint idx[] = {
				 0,  1,  2,  0,  2,  3,
				 4,  5,  6,  4,  6,  7,
				 8,  9, 10,  8, 10, 11,
				12, 13, 14, 12, 14, 15,
				16, 17, 18, 16, 18, 19,
				20, 21, 22, 20, 22, 23
			};
			verts.assign(data, data + sizeof(data) / sizeof(data[0]));
			indices.assign(idx, idx + sizeof(idx) / sizeof(idx[0]));
		}

		void BuildPlane(VertexVec& verts, IndexVec& indices)
		{
			// Plano 1x1 no eixo XZ, virado para +Y (chão).
			for (int z = 0; z <= kPlaneSegments; ++z)
			{
				for (int x = 0; x <= kPlaneSegments; ++x)
				{
					const float fx = static_cast<float>(x) / kPlaneSegments - 0.5f;
					const float fz = static_cast<float>(z) / kPlaneSegments - 0.5f;
					AddVertex(verts, glm::vec3(fx, 0.0f, fz), glm::vec3(0.0f, 1.0f, 0.0f));
				}
			}
			for (int z = 0; z < kPlaneSegments; ++z)
			{
				for (int x = 0; x < kPlaneSegments; ++x)
				{
					const GLuint a = static_cast<GLuint>(z * (kPlaneSegments + 1) + x);
					const GLuint b = a + kPlaneSegments + 1;
					indices.push_back(a);      indices.push_back(b);      indices.push_back(a + 1);
					indices.push_back(a + 1);  indices.push_back(b);      indices.push_back(b + 1);
				}
			}
		}

		void BuildSphere(VertexVec& verts, IndexVec& indices)
		{
			const float radius = 0.5f;
			const float pi = glm::pi<float>();
			for (int y = 0; y <= kSphereStacks; ++y)
			{
				const float phi = static_cast<float>(y) / kSphereStacks * pi;
				for (int x = 0; x <= kSphereSectors; ++x)
				{
					const float theta = static_cast<float>(x) / kSphereSectors * 2.0f * pi;
					const glm::vec3 n(
						std::sin(phi) * std::cos(theta),
						std::cos(phi),
						std::sin(phi) * std::sin(theta));
					AddVertex(verts, n * radius, n);
				}
			}
			for (int y = 0; y < kSphereStacks; ++y)
			{
				for (int x = 0; x < kSphereSectors; ++x)
				{
					const GLuint a = static_cast<GLuint>(y * (kSphereSectors + 1) + x);
					const GLuint b = a + kSphereSectors + 1;
					indices.push_back(a);     indices.push_back(b);     indices.push_back(a + 1);
					indices.push_back(a + 1); indices.push_back(b);     indices.push_back(b + 1);
				}
			}
		}

		void BuildCylinder(VertexVec& verts, IndexVec& indices)
		{
			const float radius = 0.5f;
			const float halfHeight = 0.5f;
			const float pi = glm::pi<float>();

			// Lateral
			const GLuint sideStart = static_cast<GLuint>(verts.size() / 6);
			for (int s = 0; s <= kCylinderSectors; ++s)
			{
				const float theta = static_cast<float>(s) / kCylinderSectors * 2.0f * pi;
				const glm::vec3 n(std::cos(theta), 0.0f, std::sin(theta));
				AddVertex(verts, n * radius + glm::vec3(0.0f, halfHeight, 0.0f), n);
				AddVertex(verts, n * radius - glm::vec3(0.0f, halfHeight, 0.0f), n);
			}
			for (int s = 0; s < kCylinderSectors; ++s)
			{
				const GLuint a = sideStart + s * 2;
				const GLuint b = a + 1;
				const GLuint c = a + 2;
				const GLuint d = a + 3;
				indices.push_back(a); indices.push_back(b); indices.push_back(c);
				indices.push_back(b); indices.push_back(d); indices.push_back(c);
			}

			// Tampa superior
			const GLuint topCenter = static_cast<GLuint>(verts.size() / 6);
			AddVertex(verts, glm::vec3(0.0f, halfHeight, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
			const GLuint topStart = static_cast<GLuint>(verts.size() / 6);
			for (int s = 0; s <= kCylinderSectors; ++s)
			{
				const float theta = static_cast<float>(s) / kCylinderSectors * 2.0f * pi;
				AddVertex(verts,
					glm::vec3(std::cos(theta) * radius, halfHeight, std::sin(theta) * radius),
					glm::vec3(0.0f, 1.0f, 0.0f));
			}
			for (int s = 0; s < kCylinderSectors; ++s)
			{
				indices.push_back(topCenter);
				indices.push_back(topStart + s);
				indices.push_back(topStart + s + 1);
			}

			// Tampa inferior
			const GLuint botCenter = static_cast<GLuint>(verts.size() / 6);
			AddVertex(verts, glm::vec3(0.0f, -halfHeight, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f));
			const GLuint botStart = static_cast<GLuint>(verts.size() / 6);
			for (int s = 0; s <= kCylinderSectors; ++s)
			{
				const float theta = static_cast<float>(s) / kCylinderSectors * 2.0f * pi;
				AddVertex(verts,
					glm::vec3(std::cos(theta) * radius, -halfHeight, std::sin(theta) * radius),
					glm::vec3(0.0f, -1.0f, 0.0f));
			}
			for (int s = 0; s < kCylinderSectors; ++s)
			{
				indices.push_back(botCenter);
				indices.push_back(botStart + s + 1);
				indices.push_back(botStart + s);
			}
		}

		void BuildCone(VertexVec& verts, IndexVec& indices)
		{
			const float radius = 0.5f;
			const float halfHeight = 0.5f;
			const float pi = glm::pi<float>();

			const float slant = std::sqrt(radius * radius + (2.0f * halfHeight) * (2.0f * halfHeight));
			const float sinSlope = (2.0f * halfHeight) / slant;
			const float cosSlope = radius / slant;
			const glm::vec3 tip(0.0f, halfHeight, 0.0f);

			// Lateral (vértice do topo duplicado por setor para normais suaves)
			for (int s = 0; s <= kConeSectors; ++s)
			{
				const float theta = static_cast<float>(s) / kConeSectors * 2.0f * pi;
				const glm::vec3 n(
					std::cos(theta) * cosSlope,
					sinSlope,
					std::sin(theta) * cosSlope);
				const glm::vec3 pBot(std::cos(theta) * radius, -halfHeight, std::sin(theta) * radius);
				AddVertex(verts, tip, n);
				AddVertex(verts, pBot, n);
			}
			for (int s = 0; s < kConeSectors; ++s)
			{
				const GLuint a = static_cast<GLuint>(s * 2);     // tip_s
				const GLuint b = a + 1;                          // rim_s
				const GLuint c = a + 2;                          // tip_{s+1}
				const GLuint d = a + 3;                          // rim_{s+1}
				indices.push_back(a); indices.push_back(b); indices.push_back(d);
				indices.push_back(a); indices.push_back(d); indices.push_back(c);
			}

			// Base
			const GLuint baseCenter = static_cast<GLuint>(verts.size() / 6);
			AddVertex(verts, glm::vec3(0.0f, -halfHeight, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f));
			const GLuint baseStart = static_cast<GLuint>(verts.size() / 6);
			for (int s = 0; s <= kConeSectors; ++s)
			{
				const float theta = static_cast<float>(s) / kConeSectors * 2.0f * pi;
				AddVertex(verts,
					glm::vec3(std::cos(theta) * radius, -halfHeight, std::sin(theta) * radius),
					glm::vec3(0.0f, -1.0f, 0.0f));
			}
			for (int s = 0; s < kConeSectors; ++s)
			{
				indices.push_back(baseCenter);
				indices.push_back(baseStart + s);
				indices.push_back(baseStart + s + 1);
			}
		}

		void BuildCapsule(VertexVec& verts, IndexVec& indices)
		{
			const float radius = 0.25f;
			const float cylHalf = 0.25f;
			const float pi = glm::pi<float>();

			// Lateral do cilindro
			const GLuint cylStart = static_cast<GLuint>(verts.size() / 6);
			for (int s = 0; s <= kCapsuleSectors; ++s)
			{
				const float theta = static_cast<float>(s) / kCapsuleSectors * 2.0f * pi;
				const glm::vec3 n(std::cos(theta), 0.0f, std::sin(theta));
				AddVertex(verts, n * radius + glm::vec3(0.0f, cylHalf, 0.0f), n);
				AddVertex(verts, n * radius - glm::vec3(0.0f, cylHalf, 0.0f), n);
			}
			for (int s = 0; s < kCapsuleSectors; ++s)
			{
				const GLuint a = cylStart + s * 2;
				const GLuint b = a + 1;
				const GLuint c = a + 2;
				const GLuint d = a + 3;
				indices.push_back(a); indices.push_back(b); indices.push_back(c);
				indices.push_back(b); indices.push_back(d); indices.push_back(c);
			}

			// Hemisfério superior
			const GLuint topStart = static_cast<GLuint>(verts.size() / 6);
			for (int stack = 0; stack <= kCapsuleCapStacks; ++stack)
			{
				const float phi = static_cast<float>(stack) / kCapsuleCapStacks * (pi * 0.5f);
				for (int s = 0; s <= kCapsuleSectors; ++s)
				{
					const float theta = static_cast<float>(s) / kCapsuleSectors * 2.0f * pi;
					const glm::vec3 n(
						std::sin(phi) * std::cos(theta),
						std::cos(phi),
						std::sin(phi) * std::sin(theta));
					AddVertex(verts, n * radius + glm::vec3(0.0f, cylHalf, 0.0f), n);
				}
			}
			for (int stack = 0; stack < kCapsuleCapStacks; ++stack)
			{
				for (int s = 0; s < kCapsuleSectors; ++s)
				{
					const GLuint a = topStart + static_cast<GLuint>(stack * (kCapsuleSectors + 1) + s);
					const GLuint b = a + kCapsuleSectors + 1;
					indices.push_back(a);     indices.push_back(a + 1); indices.push_back(b);
					indices.push_back(a + 1); indices.push_back(b + 1); indices.push_back(b);
				}
			}

			// Hemisfério inferior
			const GLuint botStart = static_cast<GLuint>(verts.size() / 6);
			for (int stack = 0; stack <= kCapsuleCapStacks; ++stack)
			{
				const float phi = pi * 0.5f +
					static_cast<float>(stack) / kCapsuleCapStacks * (pi * 0.5f);
				for (int s = 0; s <= kCapsuleSectors; ++s)
				{
					const float theta = static_cast<float>(s) / kCapsuleSectors * 2.0f * pi;
					const glm::vec3 n(
						std::sin(phi) * std::cos(theta),
						std::cos(phi),
						std::sin(phi) * std::sin(theta));
					AddVertex(verts, n * radius - glm::vec3(0.0f, cylHalf, 0.0f), n);
				}
			}
			for (int stack = 0; stack < kCapsuleCapStacks; ++stack)
			{
				for (int s = 0; s < kCapsuleSectors; ++s)
				{
					const GLuint a = botStart + static_cast<GLuint>(stack * (kCapsuleSectors + 1) + s);
					const GLuint b = a + kCapsuleSectors + 1;
					indices.push_back(a);     indices.push_back(a + 1); indices.push_back(b);
					indices.push_back(a + 1); indices.push_back(b + 1); indices.push_back(b);
				}
			}
		}

		void BuildTorus(VertexVec& verts, IndexVec& indices)
		{
			const float major = 0.35f;
			const float minor = 0.15f;
			const float pi = glm::pi<float>();

			for (int t = 0; t <= kTorusTubularSegments; ++t)
			{
				const float u = static_cast<float>(t) / kTorusTubularSegments * 2.0f * pi;
				const glm::vec3 center(std::cos(u) * major, 0.0f, std::sin(u) * major);
				for (int r = 0; r <= kTorusRadialSegments; ++r)
				{
					const float v = static_cast<float>(r) / kTorusRadialSegments * 2.0f * pi;
					const glm::vec3 n(
						std::cos(u) * std::cos(v),
						std::sin(v),
						std::sin(u) * std::cos(v));
					AddVertex(verts, center + n * minor, n);
				}
			}
			for (int t = 0; t < kTorusTubularSegments; ++t)
			{
				for (int r = 0; r < kTorusRadialSegments; ++r)
				{
					const GLuint a = static_cast<GLuint>(t * (kTorusRadialSegments + 1) + r);
					const GLuint b = a + kTorusRadialSegments + 1;
					indices.push_back(a);     indices.push_back(b);     indices.push_back(a + 1);
					indices.push_back(a + 1); indices.push_back(b);     indices.push_back(b + 1);
				}
			}
		}

		void BuildGeometry(MeshType type, VertexVec& verts, IndexVec& indices)
		{
			verts.clear();
			indices.clear();
			switch (type)
			{
			case MeshType::Cube:     BuildCube(verts, indices);     break;
			case MeshType::Sphere:   BuildSphere(verts, indices);   break;
			case MeshType::Cylinder: BuildCylinder(verts, indices); break;
			case MeshType::Capsule:  BuildCapsule(verts, indices);  break;
			case MeshType::Plane:    BuildPlane(verts, indices);    break;
			case MeshType::Cone:     BuildCone(verts, indices);     break;
			case MeshType::Torus:    BuildTorus(verts, indices);    break;
			}
		}
	}

	MeshComponent::MeshComponent(GameObject* gameObject)
		: Component(gameObject)
		, color(0.35f, 0.7f, 0.95f)
		, opacity(1.0f)
		, meshType(MeshType::Cube)
		, contextGeneration(0)
		, meshInitialized(false)
		, meshRebuildPending(false)
		, indexCount(0)
	{
	}

	MeshComponent::~MeshComponent()
	{
		if (meshInitialized && Renderer::GetContext() &&
			contextGeneration == Renderer::GetContextGeneration())
		{
			vao.Delete();
			vbo.Delete();
			ebo.Delete();
		}
	}

	void MeshComponent::SetColor(const glm::vec3& value)
	{
		if (!std::isfinite(value.x) || !std::isfinite(value.y) ||
			!std::isfinite(value.z))
		{
			LOG_WARN("Ignoring invalid Mesh color");
			return;
		}

		const glm::vec3 clampedValue(
			std::clamp(value.x, 0.0f, 1.0f),
			std::clamp(value.y, 0.0f, 1.0f),
			std::clamp(value.z, 0.0f, 1.0f));
		if (color.x != clampedValue.x || color.y != clampedValue.y ||
			color.z != clampedValue.z)
		{
			color = clampedValue;
			MarkDirty();
		}
	}

	void MeshComponent::SetOpacity(float value)
	{
		if (!std::isfinite(value))
		{
			LOG_WARN("Ignoring invalid Mesh opacity");
			return;
		}

		const float clampedValue = std::clamp(value, 0.0f, 1.0f);
		if (opacity != clampedValue)
		{
			opacity = clampedValue;
			MarkDirty();
		}
	}

	void MeshComponent::SetMeshType(MeshType type)
	{
		switch (type)
		{
		case MeshType::Cube:
		case MeshType::Sphere:
		case MeshType::Cylinder:
		case MeshType::Capsule:
		case MeshType::Plane:
		case MeshType::Cone:
		case MeshType::Torus:
			break;
		default:
			LOG_WARN("Ignoring unsupported Mesh geometry type");
			return;
		}

		if (meshType != type)
		{
			meshType = type;
			meshRebuildPending = true;
			MarkDirty();
		}
	}

	void MeshComponent::PrepareRender()
	{
		if (!Renderer::GetContext())
			return;

		const std::uint64_t currentGeneration = Renderer::GetContextGeneration();
		const bool contextChanged =
			meshInitialized && contextGeneration != currentGeneration;

		if (meshInitialized && !contextChanged && !meshRebuildPending)
			return;

		// Só apaga os buffers se o contexto atual ainda for o dono deles.
		if (meshInitialized && !contextChanged)
		{
			vao.Delete();
			vbo.Delete();
			ebo.Delete();
		}

		VertexVec vertices;
		IndexVec indices;
		BuildGeometry(meshType, vertices, indices);

		vao.Create();
		vao.Bind();
		vbo.Create(vertices.data(), vertices.size() * sizeof(GLfloat));
		ebo.Create(indices.data(), indices.size() * sizeof(GLuint));
		vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, 6 * sizeof(GLfloat), nullptr);
		vao.LinkAttrib(vbo, 1, 3, GL_FLOAT, 6 * sizeof(GLfloat),
			reinterpret_cast<void*>(3 * sizeof(GLfloat)));
		vao.Unbind();
		vbo.Unbind();
		ebo.Unbind();

		indexCount = static_cast<std::uint32_t>(indices.size());
		contextGeneration = currentGeneration;
		meshInitialized = true;
		meshRebuildPending = false;
	}

	void MeshComponent::Render(const glm::mat4& viewProjection,
		const glm::mat4& worldTransform)
	{
		const GameObject* gameObject = GetGameObject();
		const Scene* scene = gameObject ? gameObject->GetScene() : nullptr;
		if (!scene || scene->GetMode() == SceneMode::TwoD ||
			glIsEnabled(GL_DEPTH_TEST) != GL_TRUE || opacity <= 0.0f)
			return;

		PrepareRender();
		if (!meshInitialized || Renderer::GetMeshShader().GetID() == 0)
			return;

		Shader& shader = Renderer::GetMeshShader();
		shader.Activate();
		const GLint viewProjectionLocation =
			glGetUniformLocation(shader.GetID(), "viewProjection");
		const GLint modelLocation = glGetUniformLocation(shader.GetID(), "model");
		const GLint normalTransformLocation =
			glGetUniformLocation(shader.GetID(), "normalTransform");
		const GLint baseColorLocation = glGetUniformLocation(shader.GetID(), "baseColor");
		const GLint opacityLocation = glGetUniformLocation(shader.GetID(), "opacity");
		const glm::mat3 modelMatrix(worldTransform);
		const float determinant = glm::determinant(modelMatrix);
		const glm::mat3 normalTransform =
			std::isfinite(determinant) && std::abs(determinant) > 1e-8f
				? glm::transpose(glm::inverse(modelMatrix))
				: glm::mat3(1.0f);
		glUniformMatrix4fv(viewProjectionLocation, 1, GL_FALSE,
			glm::value_ptr(viewProjection));
		glUniformMatrix4fv(modelLocation, 1, GL_FALSE,
			glm::value_ptr(worldTransform));
		glUniformMatrix3fv(normalTransformLocation, 1, GL_FALSE,
			glm::value_ptr(normalTransform));
		glUniform3fv(baseColorLocation, 1, glm::value_ptr(color));
		glUniform1f(opacityLocation, opacity);

		const GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE);
		const GLboolean blendEnabled = glIsEnabled(GL_BLEND);
		GLboolean depthWriteEnabled = GL_TRUE;
		GLint cullMode = GL_BACK;
		glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWriteEnabled);
		glGetIntegerv(GL_CULL_FACE_MODE, &cullMode);
		const bool isTransparent = opacity < 1.0f;
		if (isTransparent)
		{
			glEnable(GL_BLEND);
			glDepthMask(GL_FALSE);
			glEnable(GL_CULL_FACE);
		}
		else
		{
			glDisable(GL_CULL_FACE);
		}

		const auto drawMesh = [&]()
		{
			vao.Bind();
			if (!glad_glBindVertexArray || !glad_glGenVertexArrays ||
				!glad_glDeleteVertexArrays)
			{
				vao.LinkAttrib(vbo, 0, 3, GL_FLOAT, 6 * sizeof(GLfloat), nullptr);
				vao.LinkAttrib(vbo, 1, 3, GL_FLOAT, 6 * sizeof(GLfloat),
					reinterpret_cast<void*>(3 * sizeof(GLfloat)));
				ebo.Bind();
			}
			glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount),
				GL_UNSIGNED_INT, nullptr);
			vao.Unbind();
		};
		if (isTransparent)
		{
			glCullFace(GL_FRONT);
			drawMesh();
			glCullFace(GL_BACK);
			drawMesh();
		}
		else
			drawMesh();
		glUseProgram(0);

		glDepthMask(depthWriteEnabled);
		glCullFace(static_cast<GLenum>(cullMode));
		if (cullingEnabled)
			glEnable(GL_CULL_FACE);
		else
			glDisable(GL_CULL_FACE);
		if (blendEnabled)
			glEnable(GL_BLEND);
		else
			glDisable(GL_BLEND);
	}
}