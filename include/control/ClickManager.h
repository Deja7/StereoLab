#pragma once

#include <SFML/Graphics.hpp>
#include <limits>
#include <vector>
#include <unordered_set>
#include "utility/num.h"
#include "utility/var3d.h"
#include "render/cam.h"

class Clickable {
public:
    virtual ~Clickable() = default;
    virtual void OnClick() {}
    virtual void UnClick() {}
};

class ClickZone {
public:
    virtual ~ClickZone() = default;
    virtual bool isClicked(float iX, float iY) { return false; }

    // Mniejsza wartosc = wyzszy priorytet (blizej kamery; UI ma -100000.0f)
    virtual float getClickPriority() const { return 0.0f; }

    Clickable* target = nullptr;

    bool testClick(float iX, float iY) {
        if (isClicked(iX, iY)) {
            if (target) target->OnClick();
            return true;
        }
        return false;
    }
};

class ClickZoneCircle : public ClickZone {
public:
    // Strefa klikniecia 2D (interfejs UI zawsze ma pierwszenstwo nad obiektami 3D)
    static constexpr float UI_PRIORITY = -100000.0f;

    float x = 0.0f;
    float y = 0.0f;
    float r = 0.0f;
    float priority = UI_PRIORITY;

    ClickZoneCircle() = default;
    ClickZoneCircle(float x, float y, float r, float prio = UI_PRIORITY)
        : x(x), y(y), r(r), priority(prio) {}

    bool isClicked(float iX, float iY) override {
        return ((x - iX) * (x - iX) + (y - iY) * (y - iY)) <= (r * r);
    }

    float getClickPriority() const override {
        return priority;
    }
};

class ClickZoneVertex : public ClickZone {
public:
    Var* X = nullptr;
    Var* Y = nullptr;
    Var* Z = nullptr;
    float r = 0.0f;

    ClickZoneVertex() = default;
    ClickZoneVertex(Var* iX, Var* iY, Var* iZ, float r)
        : X(iX), Y(iY), Z(iZ), r(r) {}

    bool isClicked(float iX, float iY) override {
        if (!X || !Y || !Z) return false;

        float x = 0.0f;
        float y = 0.0f;
        if (!Camera::Get().worldToScreen(
            static_cast<float>(X->val()),
            static_cast<float>(Y->val()),
            static_cast<float>(Z->val()),
            x, y)) {
            return false;
        }

        return ((x - iX) * (x - iX) + (y - iY) * (y - iY)) <= (r * r);
    }

    float getClickPriority() const override {
        if (!X || !Y || !Z) return std::numeric_limits<float>::max();

        const glm::vec3 worldPos(
            static_cast<float>(X->val()),
            static_cast<float>(Y->val()),
            static_cast<float>(Z->val())
        );
        return glm::length(worldPos - Camera::Get().position);
    }
};

#define CM ClickManager
class ClickManager {
public:
    static ClickManager& Get() {
        static ClickManager instance;
        return instance;
    }

    void RemoveZone(ClickZone* zone) {
        set.erase(zone);
    }

    void RegisterZone(ClickZone* zone) {
        if (zone) set.insert(zone);
    }

    void Run(float x, float y) {
        ClickZone* bestZone = nullptr;
        float bestPriority = std::numeric_limits<float>::max();

        for (ClickZone* Z : set) {
            if (!Z) continue;
            if (Z->isClicked(x, y)) {
                const float prio = Z->getClickPriority();
                if (!bestZone || prio < bestPriority) {
                    bestPriority = prio;
                    bestZone = Z;
                }
            }
        }

        if (bestZone) {
            if (bestZone->target) {
                bestZone->target->OnClick();
            }
            return;
        }

        // Kopia zbioru na wypadek modyfikacji stref wewnatrz UnClick()
        std::vector<ClickZone*> snapshot(set.begin(), set.end());
        for (ClickZone* Z : snapshot) {
            if (Z && Z->target) {
                Z->target->UnClick();
            }
        }
    }

private:
    std::unordered_set<ClickZone*> set;
    ClickManager() = default;

    ClickManager(const ClickManager&) = delete;
    ClickManager& operator=(const ClickManager&) = delete;
};
