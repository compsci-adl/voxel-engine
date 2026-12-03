#ifndef COMPONENT_H
#define COMPONENT_H

#include <cstdint>
#include <bitset>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using ComponentType = std::uint8_t;

const ComponentType MAX_COMPONENTS = 32;
using Signature = std::bitset<MAX_COMPONENTS>;

struct Gravity
{
	glm::vec3 force;
};

struct RigidBody
{
	glm::vec3 velocity;
	glm::vec3 acceleration;
	// kinematic bodies are moved directly (e.g. noclip) and skipped by physics
	bool kinematic = false;
};

// axis-aligned box centred on Transform::position that collides with terrain
struct BoxCollider
{
	glm::vec3 halfExtents;
	bool onGround = false;
};

struct Transform
{
	glm::vec3 position;
	glm::quat rotation;
	glm::vec3 scale;
};

#endif // COMPONENT_H