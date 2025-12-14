#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>
#include "stb_image.h"

#include "learnopengl/shader_m.h"
#include "learnopengl/camera.h"
#include "Sphere.h"
#include "Track.h"

int SCR_WIDTH = 1920;
int SCR_HEIGHT = 1080;

Camera camera(glm::vec3(0.0f, 0.0f, 30.0f)); // so the camera wont be in a weird position on the first frame
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

bool fastForward = false;
bool normalMotion = true;
float simulationTime = 0.0f;
float timeScale = 1.0f;

bool findSolar = false;
bool findLunar = false;


void processInput(GLFWwindow* window);
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);

GLuint loadTexture(const std::string& path, bool flip = true)
{
    if (flip) stbi_set_flip_vertically_on_load(true);
    int width, height, nrChannels;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
    if (!data) { std::cerr << "Failed to load texture: " << path << std::endl; return 0; }

    GLenum format = GL_RGB;
    if (nrChannels == 1) format = GL_RED;
    else if (nrChannels == 3) format = GL_RGB;
    else if (nrChannels == 4) format = GL_RGBA;

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, (format == GL_RGBA ? GL_RGBA : GL_RGB), width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
    return tex;
}

bool isSolarEclipse(const glm::vec3& sunPos, const glm::vec3& earthPos, const glm::vec3& moonPos)
{
    glm::vec3 SE = earthPos - sunPos;
    float se2 = glm::dot(SE, SE);
    if (se2 <= 0.0f) return false;

    float u = glm::dot(moonPos - sunPos, SE) / se2;
    if (u <= 0.0f || u >= 1.0f) return false;

    glm::vec3 closest = sunPos + u * SE;
    float perpDist = glm::length(moonPos - closest);

    const float MAX_PERP = 0.4f;
    return perpDist <= MAX_PERP;
}


bool isLunarEclipse(const glm::vec3& sunPos, const glm::vec3& earthPos, const glm::vec3& moonPos)
{
    glm::vec3 SM = moonPos - sunPos;
    float sm2 = glm::dot(SM, SM);
    if (sm2 <= 0.0f) return false;

    float u = glm::dot(earthPos - sunPos, SM) / sm2;
    if (u <= 0.0f || u >= 1.0f) return false;

    glm::vec3 closest = sunPos + u * SM;
    float perpDist = glm::length(earthPos - closest);

    const float MAX_PERP = 0.4f;
    return perpDist <= MAX_PERP;
}




int main()
{

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "my first actual project", NULL, NULL);
    if (!window) { std::cerr << "Failed to create window\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cerr << "Failed to init GLAD\n"; return -1; }

    glEnable(GL_DEPTH_TEST);


    // the one and only shader i used -
    // it was 100% generated bu AI
    Shader lightingShader("shaders/vs/mySphere.vs", "shaders/fs/mySphere.fs");

    Sphere sun(8.0f, 64, 64, glm::vec3(1.0f, 0.65f, 0.2f));
    Sphere earth(1.0f, 48, 48, glm::vec3(0.0f, 0.5f, 0.8f));
    Track earthTrack(glm::vec3(0.0f, 0.5f, 0.8f));
    Sphere moon(0.18f, 32, 32, glm::vec3(0.7f, 0.75f, 0.8f));
    Track moonTrack(glm::vec3(0.7f, 0.75f, 0.8f));
    Sphere mars(0.5f, 32, 32, glm::vec3(1.0f, 0.2f, 0.2f));
    Track marsTrack(glm::vec3(1.0f, 0.2f, 0.2f));
    // the tracks are the same color as the planets 


    // textures
    GLuint texSun = loadTexture("textures/sun.jpg");
    GLuint texEarth = loadTexture("textures/earth.jpg");
    GLuint texMoon = loadTexture("textures/moon.jpg");
    GLuint texMars = loadTexture("textures/mars.jpg");

    // lighting
    glm::vec3 sunColor(1.0f, 0.65f, 0.2f);
    float sunIntensity = 2.0f;

    glm::vec3 moonColor(0.7f, 0.75f, 0.8f);
    float moonIntensity = 0.5f;

    // this was necessary to set the difference between the sunlight abd the moonlight


    while (!glfwWindowShouldClose(window))
    {
        float now = (float)glfwGetTime();
        deltaTime = now - lastFrame;
        lastFrame = now;

        simulationTime += deltaTime * timeScale;

        float currentFrame = simulationTime;

        processInput(window);

        glClearColor(0.05f, 0.05f, 0.08f, 1.0f); 
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / SCR_HEIGHT, 0.1f, 300.0f);
        glm::mat4 view = camera.GetViewMatrix();


        //sun position
        glm::vec3 sunPos = glm::vec3(0.0f, 0.0f, 0.0f);


        // earth position
        float earthOrbitRadius = 50.0f;
        float earthSpeed = 0.05f;                                        //orbit was disturbed a bit by a small number for a realistic 
        //approacch
        glm::vec3 earthPos = glm::vec3(cos(currentFrame * earthSpeed) * earthOrbitRadius + 5, cos(glm::radians(22.5f))
            , sin(currentFrame * earthSpeed) * earthOrbitRadius + 1);

        // moon position
        float moonOrbitRadius = 3.0f;
        float moonSpeed = 2.0f;
        glm::vec3 moonPos = earthPos + glm::vec3(cos(currentFrame * moonSpeed) * moonOrbitRadius
            , cos(currentFrame * moonSpeed) * moonOrbitRadius / 5
            //so it wont be an actual straight circle - like in reality
            , sin(currentFrame * moonSpeed) * moonOrbitRadius);


        // mars position
        float marsOrbitRadius = 100.0f;
        float marsSpeed = 0.1f;
        glm::vec3 marsPos = glm::vec3(cos(currentFrame * marsSpeed) * marsOrbitRadius + 8, cos(glm::radians(22.5f))
            , sin(currentFrame * marsSpeed) * marsOrbitRadius);
        // this is the closest i could mimic the motion that was given in the homework file
        // the cos(22.5f) was added to the Y axis so the eclipses will be more realistic and won't happen on each turn



        //this will keep a track of the positions in arrays
        earthTrack.addPoint(earthPos);
        moonTrack.addPoint(moonPos);
        marsTrack.addPoint(marsPos);



        //movment detection for solar and lunar eclipse
        if (fastForward)
        {
            if (findSolar && isSolarEclipse(sunPos, earthPos, moonPos))
            {
                timeScale = 0.0f;
                fastForward = false;
            }

            if (findLunar && isLunarEclipse(sunPos, earthPos, moonPos))
            {
                timeScale = 0.0f;
                fastForward = false;
            }
        }


        lightingShader.use();
        lightingShader.setMat4("projection", projection);
        lightingShader.setMat4("view", view);
        lightingShader.setVec3("viewPos", camera.Position);

        // sun light in my shader
        lightingShader.setVec3("sunPos", sunPos);
        lightingShader.setVec3("sunColor", sunColor);
        lightingShader.setFloat("sunIntensity", sunIntensity);

        // moon light in my shader
        lightingShader.setVec3("moonPos", moonPos);
        lightingShader.setVec3("moonColor", moonColor);
        lightingShader.setFloat("moonIntensity", moonIntensity);
        lightingShader.setFloat("moonConstant", 1.0f);
        lightingShader.setFloat("moonLinear", 0.09f);
        lightingShader.setFloat("moonQuadratic", 0.032f);


        // drawing section

        //sun

        glm::mat4 sunmodel = glm::mat4(1.0f);
        sunmodel = glm::rotate(sunmodel, currentFrame / 10, glm::vec3(0.0f, 1.0f, 0.0f));
        sun.transformation(sunmodel);
        lightingShader.setBool("isSun", true);
        sun.draw(lightingShader, texSun);
        lightingShader.setBool("isSun", false);


        //earth

        glm::mat4 earthmodel = glm::mat4(1.0f);
        earthmodel = glm::translate(earthmodel, earthPos);
        earthmodel = glm::rotate(earthmodel, currentFrame, glm::vec3(0.0f, -1.0f, 0.0f));
        earthmodel = glm::scale(earthmodel, glm::vec3(0.6f));
        earth.transformation(earthmodel);
        lightingShader.setBool("isSun", false);
        earth.draw(lightingShader, texEarth);
        earthTrack.draw(lightingShader);


        //moon

        glm::mat4 moonmodel = glm::mat4(1.0f);
        moonmodel = glm::translate(moonmodel, moonPos);
        moon.transformation(moonmodel);
        lightingShader.setBool("isSun", false);
        moon.draw(lightingShader, texMoon);
        moonTrack.draw(lightingShader);


        //mars

        glm::mat4 marsmodel = glm::mat4(1.0f);
        marsmodel = glm::translate(marsmodel, marsPos);
        marsmodel = glm::rotate(marsmodel, currentFrame, glm::vec3(0.0f, 1.0f, 0.0f));
        mars.transformation(marsmodel);
        lightingShader.setBool("isSun", false);
        mars.draw(lightingShader, texMars);
        marsTrack.draw(lightingShader);



        glfwSwapBuffers(window);
        glfwPollEvents();
    }


    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, deltaTime + 0.05);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, deltaTime + 0.05);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, deltaTime + 0.0);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, deltaTime + 0.0);
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS)
    {
        fastForward = false;
        normalMotion = true;
        timeScale = 1.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS)
    {
        fastForward = true;
        findSolar = true;
        findLunar = false;
        timeScale = 2.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS)
    {
        fastForward = true;
        findSolar = false;
        findLunar = true;
        timeScale = 2.0f;
    }
}


void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
    glViewport(0, 0, width, height);
}

