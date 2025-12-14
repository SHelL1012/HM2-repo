#pragma once
#ifndef SPHERE_H
#define SPHERE_H

#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <learnopengl/shader_m.h>

class Sphere
{
public:
    Sphere(float radius, int sectorCount, int stackCount, glm::vec3 color = glm::vec3(1.0f));
    ~Sphere();

    void transformation(const glm::mat4& t);
    void draw(Shader& shader, GLuint texture = 0);    

    glm::vec3 color;
    glm::mat4 model;

private:
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    unsigned int VAO, VBO, EBO;

    void buildSphere(float radius, int sectorCount, int stackCount);
};

#endif
