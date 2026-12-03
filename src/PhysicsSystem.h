#ifndef PHYSICSSYSTEM_H 
#define PHYSICSSYSTEM_H 

#include <algorithm>

#include "Ecs.h"

#include "Collision.h"
#include "Component.h"
// #include "Components/Gravity.hpp"
// #include "Components/RigidBody.hpp"
// #include "Components/Thrust.hpp"
// #include "Components/Transform.hpp"
// #include "Core/Coordinator.hpp"

class PhysicsSystem : public System
{
public:
	// longest timestep simulated in one update (the first frame's dt includes
	// world pregeneration, and window drags can stall the loop)
	static constexpr float MAX_DT = 0.05f;
	// fastest an entity can fall, in world units per second
	static constexpr float TERMINAL_VELOCITY = 80.0f;
	// entities that fall below this height are moved back to respawnPosition
	static constexpr float KILL_HEIGHT = -300.0f;

	glm::vec3 respawnPosition = glm::vec3(0.0f, 10.0f, 0.0f);

	void Init();

	void Update(float dt);
};

extern Coordinator gCoordinator;

void PhysicsSystem::Init() {}

void PhysicsSystem::Update(float dt) {
    dt = std::min(dt, MAX_DT);
    ChunkManager *world = gCoordinator.mChunkManager;

    for (auto const &entity : mEntities) {
        auto &rigidBody = gCoordinator.GetComponent<RigidBody>(entity);
        auto &transform = gCoordinator.GetComponent<Transform>(entity);

        if (rigidBody.kinematic) {
            continue;
        }

        // Forces
        auto const &gravity = gCoordinator.GetComponent<Gravity>(entity);

        if (!gCoordinator.HasComponent<BoxCollider>(entity)) {
            transform.position += rigidBody.velocity * dt;
            rigidBody.velocity += gravity.force * dt;
            continue;
        }

        auto &collider = gCoordinator.GetComponent<BoxCollider>(entity);

        rigidBody.velocity += gravity.force * dt;
        rigidBody.velocity.y = std::max(rigidBody.velocity.y, -TERMINAL_VELOCITY);
        glm::vec3 delta = rigidBody.velocity * dt;

        // wait for the terrain around the entity to be generated, otherwise
        // it would fall through chunks that are still empty
        glm::vec3 boxMin = transform.position - collider.halfExtents;
        glm::vec3 boxMax = transform.position + collider.halfExtents;
        if (world == nullptr ||
            !world->isRegionReady(glm::min(boxMin, boxMin + delta),
                                  glm::max(boxMax, boxMax + delta))) {
            rigidBody.velocity = glm::vec3(0.0f);
            continue;
        }

        glm::bvec3 blocked = Collision::moveAndCollide(
            transform.position, collider.halfExtents, delta,
            [world](int x, int y, int z) { return world->isBlockSolid(x, y, z); });

        collider.onGround = blocked.y && rigidBody.velocity.y < 0.0f;
        if (blocked.x) rigidBody.velocity.x = 0.0f;
        if (blocked.y) rigidBody.velocity.y = 0.0f;
        if (blocked.z) rigidBody.velocity.z = 0.0f;

        if (transform.position.y < KILL_HEIGHT) {
            transform.position = respawnPosition;
            rigidBody.velocity = glm::vec3(0.0f);
            collider.onGround = false;
        }
    }
}

#endif // PHYSICSSYSTEM_H