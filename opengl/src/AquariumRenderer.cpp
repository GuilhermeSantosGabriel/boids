#include "AquariumRenderer.hpp"
#include "BoidSimulation.hpp"

#include <glm/gtc/type_ptr.hpp>
#include <vector>

AquariumRenderer::AquariumRenderer()
    : shader_(
        std::string(BOIDS_ASSET_DIR) + "/shaders/line.vert",
        std::string(BOIDS_ASSET_DIR) + "/shaders/line.frag"
    ),
    floorShader_(
        std::string(BOIDS_ASSET_DIR) + "/shaders/floor.vert",
        std::string(BOIDS_ASSET_DIR) + "/shaders/floor.frag"
    )
{
    const glm::vec3 b = BoidSimulation::bounds();


    const glm::vec3 corners[] = {
        {-b.x,-b.y,-b.z}, { b.x,-b.y,-b.z}, { b.x, b.y,-b.z}, {-b.x, b.y,-b.z},
        {-b.x,-b.y, b.z}, { b.x,-b.y, b.z}, { b.x, b.y, b.z}, {-b.x, b.y, b.z}
    };

    constexpr int edges[][2] = {
        {0,1},{1,2},{2,3},{3,0},
        {4,5},{5,6},{6,7},{7,4},
        {0,4},{1,5},{2,6},{3,7}
    };

    std::vector<float> vertices;

    for (const auto& edge : edges) {
        for (int endpoint : edge) {
            const glm::vec3& p = corners[endpoint];
            vertices.insert(vertices.end(), {p.x,p.y,p.z});
        }
    }

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
        vertices.data(),
        GL_STATIC_DRAW
    );

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        3 * sizeof(float), nullptr
    );

    glBindVertexArray(0);


    //FLOOR
    const float halfWidth = b.x;
    const float halfDepth = b.z;
    const float floorHeight = 0.3f;

    const float top = -b.y;
    const float bottom = top - floorHeight;

    const glm::vec3 c[] = {
        {-halfWidth, bottom, -halfDepth},
        { halfWidth, bottom, -halfDepth},
        { halfWidth, top,    -halfDepth},
        {-halfWidth, top,    -halfDepth},

        {-halfWidth, bottom, halfDepth},
        { halfWidth, bottom, halfDepth},
        { halfWidth, top,    halfDepth},
        {-halfWidth, top,    halfDepth}
    };

    // Two triangles per face, six faces.
    constexpr int faces[][6] = {
        {0, 1, 2, 0, 2, 3}, // Front
        {5, 4, 7, 5, 7, 6}, // Back
        {4, 0, 3, 4, 3, 7}, // Left
        {1, 5, 6, 1, 6, 2}, // Right
        {3, 2, 6, 3, 6, 7}, // Top
        {4, 5, 1, 4, 1, 0}  // Bottom
    };

    std::vector<float> floorVertices;

    for (const auto& face : faces) {
        for (int index : face) {
            const glm::vec3& p = c[index];

            floorVertices.insert(
                floorVertices.end(),
                {p.x, p.y, p.z}
            );
        }
    }

    glGenVertexArrays(1, &floorVao_);
    glGenBuffers(1, &floorVbo_);

    glBindVertexArray(floorVao_);

    glBindBuffer(GL_ARRAY_BUFFER, floorVbo_);

    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(floorVertices.size() * sizeof(float)),
        floorVertices.data(),
        GL_STATIC_DRAW
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        3 * sizeof(float), nullptr
    );

    glBindVertexArray(0);
}

AquariumRenderer::~AquariumRenderer()
{
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);

    if (floorVbo_) glDeleteBuffers(1, &floorVbo_);
    if (floorVao_) glDeleteVertexArrays(1, &floorVao_);
}

void AquariumRenderer::draw(
    const glm::mat4& view,
    const glm::mat4& projection
)
{
    // ----------------------------------------
    // Draw floor
    // ----------------------------------------

    floorShader_.use();

    glUniformMatrix4fv(
        floorShader_.uniform("view"),
        1, GL_FALSE,
        glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        floorShader_.uniform("projection"),
        1, GL_FALSE,
        glm::value_ptr(projection)
    );

    // Dark blue-gray floor.
    glUniform3f(
        floorShader_.uniform("floorColor"),
        0.035f, 0.085f, 0.12f
    );

    glBindVertexArray(floorVao_);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);


    // ----------------------------------------
    // Draw aquarium wireframe
    // ----------------------------------------

    shader_.use();

    glUniformMatrix4fv(
        shader_.uniform("view"),
        1, GL_FALSE,
        glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        shader_.uniform("projection"),
        1, GL_FALSE,
        glm::value_ptr(projection)
    );

    glBindVertexArray(vao_);
    glDrawArrays(GL_LINES, 0, 24);
    glBindVertexArray(0);
}