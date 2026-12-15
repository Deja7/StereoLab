#pragma once
#include <cmath>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include "utility/vec.h"
#include "utility/globalSettings.h"

class Camera {
public:
    static Camera& Get()
    {
        static Camera instance;
        return instance;
    }

    float FOV = 70.f;
    glm::vec3 position = glm::vec3(0.0f, 0.9f, 3.2f);
    glm::quat orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

    glm::vec3 getForward() const {
        return glm::normalize(orientation * glm::vec3(0.0f, 0.0f, -1.0f));
    }

    glm::vec3 getRight() const {
        return glm::normalize(orientation * glm::vec3(1.0f, 0.0f, 0.0f));
    }

    glm::vec3 getUp() const {
        return glm::normalize(orientation * glm::vec3(0.0f, 1.0f, 0.0f));
    }

    glm::mat4 getViewMatrix() const {
        glm::mat4 rot = glm::mat4_cast(glm::conjugate(orientation));
        glm::mat4 trans = glm::translate(glm::mat4(1.0f), -position);
        return rot * trans;
    }

    glm::mat4 getProjectionMatrix(float aspect) const {
        if (aspect <= 0.0001f) aspect = 1.0f;
        return glm::perspective(
            glm::radians(FOV),
            aspect,
            GS::Get().CameraNearPlane,
            GS::Get().CameraFarPlane
        );
    }

    // Przelicza punkt 3D ze swiata na wspolrzedne 2D ekranu SFML (Y w dol).
    // Zwraca false, jesli punkt jest za kamera lub poza zakresem near/far.
    bool worldToScreen(const glm::vec3& worldPos, float& outX, float& outY) const {
        const float screenW = GS::Get().ScreenRes.x;
        const float screenH = GS::Get().ScreenRes.y;
        if (screenW <= 0.0f || screenH <= 0.0f) return false;

        const glm::mat4 view = getViewMatrix();
        const glm::mat4 proj = getProjectionMatrix(screenW / screenH);

        const glm::vec4 clip = proj * view * glm::vec4(worldPos, 1.0f);
        if (clip.w <= 0.0f) return false; // punkt za kamera

        const glm::vec3 ndc = glm::vec3(clip) / clip.w;
        if (ndc.z < -1.0f || ndc.z > 1.0f) return false; // poza zakresem near/far

        // OpenGL NDC [-1, 1] (Y w gore) -> wspolrzedne okna SFML [0..W, 0..H] (Y w dol)
        outX = (ndc.x * 0.5f + 0.5f) * screenW;
        outY = (0.5f - ndc.y * 0.5f) * screenH;
        return true;
    }

    bool worldToScreen(float wx, float wy, float wz, float& outX, float& outY) const {
        return worldToScreen(glm::vec3(wx, wy, wz), outX, outY);
    }

    void rotate(float yawDeltaRad, float pitchDeltaRad) {
        glm::quat yawQuat = glm::angleAxis(yawDeltaRad, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::quat pitchQuat = glm::angleAxis(pitchDeltaRad, glm::vec3(1.0f, 0.0f, 0.0f));

        glm::quat candidate = glm::normalize(yawQuat * orientation * pitchQuat);
        glm::vec3 fwd = candidate * glm::vec3(0.0f, 0.0f, -1.0f);
        glm::vec3 up = candidate * glm::vec3(0.0f, 1.0f, 0.0f);

        // Ograniczenie pitchu, aby kamera nie przewrocila sie przez zenit/nadir
        if (std::abs(fwd.y) < 0.995f && up.y > 0.0f) {
            orientation = candidate;
        }
        else {
            orientation = glm::normalize(yawQuat * orientation);
        }
    }

    void update(float dt, const sf::RenderWindow& window) {
        if (!window.hasFocus()) {
            isRotating = false;
            return;
        }

        // Ruch WSAD wzgledem aktualnego kierunku patrzenia + Space/LShift gora/dol
        glm::vec3 moveDir(0.0f);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) moveDir += getForward();
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) moveDir -= getForward();
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) moveDir += getRight();
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) moveDir -= getRight();
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Space)) moveDir += glm::vec3(0.0f, 1.0f, 0.0f);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::LShift)) moveDir -= glm::vec3(0.0f, 1.0f, 0.0f);

        if (glm::length(moveDir) > 0.0001f) {
            position += glm::normalize(moveDir) * GS::Get().CameraMoveSpeed * dt;
        }

        // Obrot kamera: prawy przycisk myszy + ruch mysza
        if (sf::Mouse::isButtonPressed(sf::Mouse::Right)) {
            sf::Vector2i mousePos = sf::Mouse::getPosition(window);
            if (!isRotating) {
                isRotating = true;
                lastMousePos = mousePos;
            }
            else {
                float dx = static_cast<float>(mousePos.x - lastMousePos.x);
                float dy = static_cast<float>(mousePos.y - lastMousePos.y);
                lastMousePos = mousePos;

                if (dx != 0.0f || dy != 0.0f) {
                    float sens = GS::Get().CameraMouseSensitivity;
                    rotate(-dx * sens, -dy * sens);
                }
            }
        }
        else {
            isRotating = false;
        }
    }

private:
    bool isRotating = false;
    sf::Vector2i lastMousePos = sf::Vector2i(0, 0);

    Camera() {
        // Domyslnie lekkie pochylenie w dol w strone (0, 0, 0)
        float initialPitch = -std::atan2(position.y, position.z);
        orientation = glm::normalize(glm::angleAxis(initialPitch, glm::vec3(1.0f, 0.0f, 0.0f)));
    }

    Camera(const Camera&) = delete;
    Camera& operator=(const Camera&) = delete;
};
