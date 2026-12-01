#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <cstddef>

struct Boid {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};

    std::size_t schoolId = 0;
    std::size_t textureId = 0;

    float scaleVariation = 1.0f;
    glm::vec3 acceleration{0.0f};
};

struct FishSchool {
    std::string name = "def";

    std::vector<std::string> textures;
    std::size_t count = 0;

    float scale = 1.0f;

    float maxSpeed = 3.2f;
    float minSpeed = 0.85f;
    float neighborRadius = 2.25f;
    float personalSpace = 0.82f;

    float separationWeight = 2.8f;
    float alignmentWeight = 1.25f;
    float cohesionWeight = 0.72f;

    // PREDATOR STUFF

    bool isPredator = false;

    float fearRadius = 2.5f;
    float fearStrength = 10.0f;
};

struct Submarine {
    glm::vec3 position{0.0f};
    float repulsionRadius = 2.5f;
    float repulsionStrength = 12.0f;
    bool enabled = false;
};

class BoidSimulation {
public:
    explicit BoidSimulation(std::size_t count = 55);

    void update(float deltaTime);
    void reset();

    BoidSimulation(std::size_t count, std::vector<FishSchool> schools);
    

    const std::vector<Boid>& boids() const { return boids_; }
    const std::vector<FishSchool>& schools() const { return schools_; }
    void setSchools(std::vector<FishSchool> schools);

    bool paused() const { return paused_; }
    void togglePaused() { paused_ = !paused_; }

    void setCount(std::size_t count);
    void setSpecies(std::vector<FishSchool> species);

    void setSubmarine(const Submarine& submarine) {
        submarine_ = submarine;
    }

    const Submarine& submarine() const {
        return submarine_;
    }

    static glm::vec3 bounds() { return {17.4f, 9.6f, 8.4f}; }


private:

    std::vector<Boid> boids_;
    std::vector<FishSchool> schools_{FishSchool{}};

    Submarine submarine_;
    bool paused_ = false;

    float boundaryWeight_ = 10.0f;
};