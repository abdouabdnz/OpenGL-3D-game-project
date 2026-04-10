// Light.hpp
#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <iostream>

// Base Light class
struct Light {
    glm::vec3 position;
    glm::vec3 color;
    float intensity;
    bool isActive;

    Light(glm::vec3 pos = glm::vec3(0.0f), 
          glm::vec3 col = glm::vec3(1.0f),
          float intens = 1.0f) 
        : position(pos), color(col), intensity(intens), isActive(true) {}
    
    virtual ~Light() = default;
};

// Point light (in the end i didnt use it)
struct PointLight : public Light {
    float constant;    // attenuation factors
    float linear;
    float quadratic;

    PointLight(glm::vec3 pos = glm::vec3(0.0f),
              glm::vec3 col = glm::vec3(1.0f),
              float intens = 1.0f,
              float cons = 1.0f,
              float lin = 0.09f,
              float quad = 0.032f)
        : Light(pos, col, intens),
          constant(cons),
          linear(lin),
          quadratic(quad) {}
};

// Spotlight 
struct SpotLight : public Light {
    glm::vec3 direction;
    float cutOff;         // inner cone
    float outerCutOff;    // outer cone
    float constant;       // attenuation factors
    float linear;
    float quadratic;

    SpotLight(glm::vec3 pos = glm::vec3(0.0f),
              glm::vec3 dir = glm::vec3(0.0f, 0.0f, -1.0f),
              glm::vec3 col = glm::vec3(1.0f),
              float intens = 1.0f,
              float inner = glm::cos(glm::radians(12.5f)),
              float outer = glm::cos(glm::radians(17.5f)))
        : Light(pos, col, intens),
          direction(dir),
          cutOff(inner),
          outerCutOff(outer),
          constant(1.0f),
          linear(0.09f),
          quadratic(0.032f) {}
};

// Light Manager class
class LightManager {
private:
    static const int MAX_POINT_LIGHTS = 4;
    static const int MAX_SPOT_LIGHTS = 40;
    
    std::vector<PointLight> pointLights;
    std::vector<SpotLight> spotLights;
    
public:
    LightManager() {
        pointLights.reserve(MAX_POINT_LIGHTS);
        spotLights.reserve(MAX_SPOT_LIGHTS);
    }

    void addPointLight(const PointLight& light) {
        if (pointLights.size() < MAX_POINT_LIGHTS) {
            pointLights.push_back(light);
        }
    }

    void addSpotLight(const SpotLight& light) {
        if (spotLights.size() < MAX_SPOT_LIGHTS) {
            spotLights.push_back(light);
        }
    }

    void updateSpotLight(size_t index, const glm::vec3& position, const glm::vec3& direction) {
        if (index < spotLights.size()) {

            spotLights[index].position = position;
            spotLights[index].direction = direction;
        }
    
    }

    void toggleSpotLight(size_t index) {
        if (index < spotLights.size()) {
            spotLights[index].isActive = !spotLights[index].isActive;
        }
    }

    void updatePointLight(size_t index, const glm::vec3& position) {
        if (index < pointLights.size()) {
            pointLights[index].position = position;
        }
    }

    // Method to update shader uniforms
    void updateShaderUniforms(GLuint shaderProgram) {
        // Point lights (didnt end up using it)
        glUniform1i(glGetUniformLocation(shaderProgram, "numPointLights"), pointLights.size());
        for (size_t i = 0; i < pointLights.size(); i++) {
            std::string number = std::to_string(i);
            glUniform3fv(glGetUniformLocation(shaderProgram, ("pointLights[" + number + "].position").c_str()), 1, &pointLights[i].position[0]);
            glUniform3fv(glGetUniformLocation(shaderProgram, ("pointLights[" + number + "].color").c_str()), 1, &pointLights[i].color[0]);
            glUniform1f(glGetUniformLocation(shaderProgram, ("pointLights[" + number + "].intensity").c_str()), pointLights[i].intensity);
            glUniform1f(glGetUniformLocation(shaderProgram, ("pointLights[" + number + "].constant").c_str()), pointLights[i].constant);
            glUniform1f(glGetUniformLocation(shaderProgram, ("pointLights[" + number + "].linear").c_str()), pointLights[i].linear);
            glUniform1f(glGetUniformLocation(shaderProgram, ("pointLights[" + number + "].quadratic").c_str()), pointLights[i].quadratic);
        }

        // Spot lights
        glUniform1i(glGetUniformLocation(shaderProgram, "numSpotLights"), spotLights.size());
        for (size_t i = 0; i < spotLights.size(); i++) {
            std::string number = std::to_string(i);
            // If the spotlight is inactive, set intensity to 0
            float effectiveIntensity = spotLights[i].isActive ? spotLights[i].intensity : 0.0f;

            glUniform3fv(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].position").c_str()), 1, &spotLights[i].position[0]);
            glUniform3fv(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].direction").c_str()), 1, &spotLights[i].direction[0]);
            glUniform3fv(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].color").c_str()), 1, &spotLights[i].color[0]);
            //glUniform1f(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].intensity").c_str()), spotLights[i].intensity);
            glUniform1f(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].intensity").c_str()), effectiveIntensity);
            glUniform1f(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].cutOff").c_str()), spotLights[i].cutOff);
            glUniform1f(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].outerCutOff").c_str()), spotLights[i].outerCutOff);
            glUniform1f(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].constant").c_str()), spotLights[i].constant);
            glUniform1f(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].linear").c_str()), spotLights[i].linear);
            glUniform1f(glGetUniformLocation(shaderProgram, ("spotLights[" + number + "].quadratic").c_str()), spotLights[i].quadratic);
        }
    }
};

