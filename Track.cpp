#include "Track.h"
#include <glad/glad.h>


Track::Track(glm::vec3 c)
{
    color = c;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glBindVertexArray(0);
}

void Track::addPoint(const glm::vec3& p)
{
    points.push_back(p);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(glm::vec3), points.data(), GL_DYNAMIC_DRAW);
}

void Track::draw(Shader& shader)
{
    shader.setBool("noLighting", true);
    shader.setBool("unlit", true);
    shader.setMat4("model", glm::mat4(1.0f));
    shader.setVec3("objectColor", color);
    shader.setBool("hasTexture", false);
    shader.setBool("isSun", false);

    glPointSize(0.1f);

    glBindVertexArray(VAO);
    glDrawArrays(GL_POINTS, 0, points.size());

    shader.setBool("unlit", false);
    shader.setBool("noLighting", false);
}
