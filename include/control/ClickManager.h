#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <unordered_set>
#include "utility/num.h"
#include "utility/var3d.h"
#include "render/cam.h"

class Clickable {
public:
    virtual void OnClick() {}
};

class ClickZone {
public:
    virtual bool isClicked(float iX, float iY) { return false; }
    Clickable* target;
    void testClick(float iX, float iY) {
        if (isClicked(iX, iY))
            target->OnClick();
    }
};

class ClickZoneCircle : public ClickZone {
public:
    //circle click zone
    float x;
    float y;
    float r;
    ClickZoneCircle() {}
    ClickZoneCircle(float x, float y, float r) :x(x), y(y), r(r) {}
    bool isClicked(float iX, float iY) {
        return ((x - iX) * (x - iX) + (y - iY) * (y - iY)) <= (r * r);
    }
};

class ClickZoneVertex : public ClickZone {
public:
    Var* X;
    Var* Y;
    Var* Z;
    float r;
    ClickZoneVertex() {}
    ClickZoneVertex(Var* iX, Var* iY, Var* iZ, float r) :X(iX), Y(iY), Z(iY), r(r) {}

    bool isClicked(float iX, float iY) {
        if (!X || !Y || !Z) return false;

        const float screenW = GS::Get().ScreenRes.x;
        const float screenH = GS::Get().ScreenRes.y;
        if (screenW <= 0.0f || screenH <= 0.0f) return false;

        const Camera& cam = Camera::Get();
        const glm::mat4 view = cam.getViewMatrix();
        const glm::mat4 proj = cam.getProjectionMatrix(screenW / screenH);

        const glm::vec3 worldPos(
            static_cast<float>(X->val()),
            static_cast<float>(Y->val()),
            static_cast<float>(Z->val())
        );

        const glm::vec4 clip = proj * view * glm::vec4(worldPos, 1.0f);
        if (clip.w <= 0.0f) return false; // punkt za kamera

        const glm::vec3 ndc = glm::vec3(clip) / clip.w;
        if (ndc.z < -1.0f || ndc.z > 1.0f) return false; // poza zakresem near/far

        // OpenGL NDC [-1, 1] (Y w gore) -> wspolrzedne okna SFML [0..W, 0..H] (Y w dol)
        float x = (ndc.x * 0.5f + 0.5f) * screenW;
        float y = (0.5f - ndc.y * 0.5f) * screenH;

        return ((x - iX) * (x - iX) + (y - iY) * (y - iY)) <= (r * r);
    }
};

#define CM ClickManager
class ClickManager{
public:
    static ClickManager& Get() {
        static ClickManager instance;
        return instance;
    }


    void RemoveZone(ClickZone* zone) {
        set.erase(zone);
    }
    void RegisterZone(ClickZone* zone) {
        set.insert(zone);
    }

    void Run(float x, float y) {
        for (auto Z : set) {
            Z->testClick(x, y);
        }
    }

private:
    std::unordered_set<ClickZone*>set;
    ClickManager() = default;

    ClickManager(const ClickManager&) = delete;
    ClickManager& operator=(const ClickManager&) = delete;
};
