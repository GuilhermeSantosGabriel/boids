#include "BoidSimulation.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>
#include <utility>

namespace {

float randomFloat(float low, float high)
{
    static thread_local std::mt19937 generator(std::random_device{}());
    return std::uniform_real_distribution<float>(low, high)(generator);
}

glm::vec3 limitMagnitude(const glm::vec3& value, float maximum)
{
    const float lengthSquared = glm::dot(value, value);

    if (lengthSquared > maximum * maximum && lengthSquared > 0.0f)
        return value * (maximum / std::sqrt(lengthSquared));

    return value;
}

std::size_t randomIndex(std::size_t count)
{
    static thread_local std::mt19937 generator(std::random_device{}());
    return std::uniform_int_distribution<std::size_t>(0, count - 1)(generator);
}

} // namespace

BoidSimulation::BoidSimulation(std::size_t count)
{
    FishSchool defaultSchool;

    defaultSchool.textures = {
        std::string(BOIDS_ASSET_DIR) + "/textures/fish.png"
    };

    schools_.push_back(defaultSchool);
    setCount(count);
}

BoidSimulation::BoidSimulation(
    std::size_t count,
    std::vector<FishSchool> schools
)
{
    setSchools(std::move(schools));
    setCount(count);
}

void BoidSimulation::setCount(std::size_t count)
{
    count = std::clamp<std::size_t>(count, 1, 2000);

    boids_.resize(count);
    reset();
}

void BoidSimulation::setSchools(std::vector<FishSchool> schools)
{
    if (schools.empty())
        schools.push_back(FishSchool{});

    for (const FishSchool& school : schools) {
        if (school.textures.empty()) {
            throw std::invalid_argument(
                "forgot texture bro"
            );
        }
    }

    schools_ = std::move(schools);
    reset();
}

void BoidSimulation::reset()
{
    const glm::vec3 extent = bounds();

    std::size_t boidIndex = 0;

    for (std::size_t schoolId = 0;
         schoolId < schools_.size();
         ++schoolId) {

        const FishSchool& school = schools_[schoolId];

        for (std::size_t j = 0;
             j < school.count && boidIndex < boids_.size();
             ++j, ++boidIndex) {

            Boid& boid = boids_[boidIndex];

            boid.schoolId = schoolId;
            boid.textureId = randomIndex(school.textures.size());
            boid.scaleVariation = randomFloat(0.8f, 1.2f);

            boid.position = {
                randomFloat(-extent.x * 0.82f, extent.x * 0.82f),
                randomFloat(-extent.y * 0.82f, extent.y * 0.82f),
                randomFloat(-extent.z * 0.82f, extent.z * 0.82f)
            };

            glm::vec3 direction{
                randomFloat(-1.0f, 1.0f),
                randomFloat(-1.0f, 1.0f),
                randomFloat(-1.0f, 1.0f)
            };

            if (glm::dot(direction, direction) < 0.001f)
                direction = {1.0f, 0.0f, 0.0f};

            direction = glm::normalize(direction);

            boid.velocity = direction *
                randomFloat(school.minSpeed, school.maxSpeed);

            boid.acceleration = glm::vec3(0.0f);
        }
    }

    // Assign any remaining fish to the first school.
    while (boidIndex < boids_.size()) {
        Boid& boid = boids_[boidIndex];

        const FishSchool& school = schools_[0];

        boid.schoolId = 0;
        boid.textureId = randomIndex(school.textures.size());
        boid.scaleVariation = randomFloat(0.8f, 1.2f);

        boid.position = {
            randomFloat(-extent.x * 0.82f, extent.x * 0.82f),
            randomFloat(-extent.y * 0.82f, extent.y * 0.82f),
            randomFloat(-extent.z * 0.82f, extent.z * 0.82f)
        };

        glm::vec3 direction{
            randomFloat(-1.0f, 1.0f),
            randomFloat(-1.0f, 1.0f),
            randomFloat(-1.0f, 1.0f)
        };

        if (glm::dot(direction, direction) < 0.001f)
            direction = {1.0f, 0.0f, 0.0f};

        direction = glm::normalize(direction);

        boid.velocity = direction *
            randomFloat(school.minSpeed, school.maxSpeed);

        boid.acceleration = glm::vec3(0.0f);

        ++boidIndex;
    }
}

void BoidSimulation::update(float deltaTime)
{
    if (paused_ || boids_.empty())
        return;

    // Avoid a large simulation jump if the window was dragged
    // or paused by the operating system.
    const float dt = std::min(deltaTime, 0.04f);

    const glm::vec3 extent = bounds();

    // Read from the old state and write into a separate array.
    // This avoids order-dependent updates.
    std::vector<Boid> next = boids_;

    for (std::size_t i = 0; i < boids_.size(); ++i) {
        const Boid& self = boids_[i];
        const FishSchool& fishSpecies = schools_[self.schoolId];

        const float neighborRadiusSquared =
            fishSpecies.neighborRadius * fishSpecies.neighborRadius;

        const float personalSpaceSquared =
            fishSpecies.personalSpace * fishSpecies.personalSpace;

        glm::vec3 separation{0.0f};
        glm::vec3 averageVelocity{0.0f};
        glm::vec3 centerOfMass{0.0f};

        int sameSpeciesCount = 0;

        glm::vec3 predatorAvoidance{0.0f};

        for (std::size_t j = 0; j < boids_.size(); ++j) {
            if (i == j)
                continue;

            const Boid& other = boids_[j];

            const glm::vec3 offset =
                other.position - self.position;

            const float distanceSquared =
                glm::dot(offset, offset);

            if (distanceSquared < 1.0e-8f)
                continue;

            const float distance = std::sqrt(distanceSquared);

            // Predator avoidance.
            if (other.schoolId != self.schoolId) {
                const FishSchool& otherSchool =
                    schools_[other.schoolId];

                if (otherSchool.isPredator &&
                    distance < otherSchool.fearRadius) {

                    const float influence =
                        1.0f - distance / otherSchool.fearRadius;

                    predatorAvoidance -=
                        (offset / distance) *
                        otherSchool.fearStrength *
                        influence * influence;
                }
            }

            // Normal flocking only considers nearby fish.
            if (distanceSquared >= neighborRadiusSquared)
                continue;

            // Separation applies to every species.
            if (distanceSquared < personalSpaceSquared)
                separation -= offset / distance;

            // Alignment and cohesion only apply to the same species.
            if (other.schoolId == self.schoolId) {
                averageVelocity += other.velocity;
                centerOfMass += other.position;
                ++sameSpeciesCount;
            }
        }

        glm::vec3 acceleration{0.0f};

        // Separation is independent of species.
        acceleration += separation * fishSpecies.separationWeight;

        // Avoidance of predator schools.
        acceleration += predatorAvoidance;

        // Alignment and cohesion are species-specific.
        if (sameSpeciesCount > 0) {
            averageVelocity /= static_cast<float>(sameSpeciesCount);
            centerOfMass /= static_cast<float>(sameSpeciesCount);

            acceleration +=
                (averageVelocity - self.velocity) *
                fishSpecies.alignmentWeight;

            acceleration +=
                (centerOfMass - self.position) *
                fishSpecies.cohesionWeight;
        }

        // Soft steering away from the six aquarium walls.
        const float margin = 1.15f;

        auto wallForce = [margin](float coordinate, float halfExtent) {
            const float distanceToPositiveWall =
                halfExtent - coordinate;

            const float distanceToNegativeWall =
                halfExtent + coordinate;

            float force = 0.0f;

            if (distanceToPositiveWall < margin)
                force -= (margin - distanceToPositiveWall) / margin;

            if (distanceToNegativeWall < margin)
                force += (margin - distanceToNegativeWall) / margin;

            return force;
        };

        acceleration += glm::vec3(
            wallForce(self.position.x, extent.x),
            wallForce(self.position.y, extent.y),
            wallForce(self.position.z, extent.z)
        ) * boundaryWeight_;

        // Limit the target acceleration.
        glm::vec3 targetAcceleration =
            limitMagnitude(acceleration, 8.0f);

        // Smooth acceleration changes over time.
        constexpr float accelerationSmoothingTime = 0.06f;

        const float smoothing =
            1.0f - std::exp(-dt / accelerationSmoothingTime);

        glm::vec3 smoothedAcceleration = glm::mix(
            self.acceleration,
            targetAcceleration,
            smoothing
        );

        // Integrate acceleration into velocity.
        glm::vec3 velocity =
            self.velocity + smoothedAcceleration * dt;

        // Maintain the existing speed limits.
        float speed = glm::length(velocity);

        if (speed < 1.0e-5f) {
            velocity = {fishSpecies.maxSpeed, 0.0f, 0.0f};
            speed = fishSpecies.maxSpeed;
        }

        if (speed > fishSpecies.maxSpeed) {
            velocity = velocity / speed * fishSpecies.maxSpeed;
        }
        else if (speed < fishSpecies.minSpeed) {
            velocity = velocity / speed * fishSpecies.minSpeed;
        }

        next[i].acceleration = smoothedAcceleration;
        next[i].velocity = velocity;
        next[i].position = self.position + velocity * dt;

        // Final safety clamp prevents numerical drift outside the tank.
        const float inset = 0.12f;

        next[i].position.x = std::clamp(
            next[i].position.x,
            -extent.x + inset,
            extent.x - inset
        );

        next[i].position.y = std::clamp(
            next[i].position.y,
            -extent.y + inset,
            extent.y - inset
        );

        next[i].position.z = std::clamp(
            next[i].position.z,
            -extent.z + inset,
            extent.z - inset
        );
    }

    boids_.swap(next);
}