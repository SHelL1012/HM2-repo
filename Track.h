#pragma once
#ifndef TRACK_H
#define TRACK_H

#include <vector>
#include <glm/glm.hpp>
#include <learnopengl/shader_m.h>

class Track
{
public:
    Track(glm::vec3 color = glm::vec3(1.0f));

    void addPoint(const glm::vec3& p);
    void draw(Shader& shader);

private:
    std::vector<glm::vec3> points;
    
    unsigned int VAO, VBO;
    glm::vec3 color;
};

#endif
