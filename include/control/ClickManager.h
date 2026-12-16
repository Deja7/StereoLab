#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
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
    static constexpr float VERTEX_PRIORITY_OFFSET = -10000.0f;

    Var* X = nullptr;
    Var* Y = nullptr;
    Var* Z = nullptr;
    float r = 0.0f;           // aktualny obliczony promien ekranowy (px)
    float worldRadius = 0.0f; // 0 => uzyj automatycznie GS::Get().VertexRadius
    float hitPadding = 3.0f;  // dodatkowy margines w pikselach ulatwiajacy trafienie
    float minScreenRadius = 5.0f;

    ClickZoneVertex() = default;
    ClickZoneVertex(Var* iX, Var* iY, Var* iZ, float customWorldRadius = 0.0f)
        : X(iX), Y(iY), Z(iZ), worldRadius(customWorldRadius) {}

    bool isClicked(float iX, float iY) override {
        if (!X || !Y || !Z) return false;

        const Camera& cam = Camera::Get();
        float sx = 0.0f, sy = 0.0f, clipW = 0.0f;
        if (!cam.worldToScreen(
            static_cast<float>(X->val()),
            static_cast<float>(Y->val()),
            static_cast<float>(Z->val()),
            sx, sy, &clipW)) {
            return false;
        }

        const float wr = (worldRadius > 0.0f) ? worldRadius : GS::Get().VertexRadius;
        const float renderedScreenR = cam.worldRadiusToScreen(wr, clipW);
        r = std::max(renderedScreenR + hitPadding, minScreenRadius);

        const float dx = sx - iX;
        const float dy = sy - iY;
        return (dx * dx + dy * dy) <= (r * r);
    }

    float getClickPriority() const override {
        if (!X || !Y || !Z) return std::numeric_limits<float>::max();

        const glm::vec3 worldPos(
            static_cast<float>(X->val()),
            static_cast<float>(Y->val()),
            static_cast<float>(Z->val())
        );
        // Wierzcholki zawsze maja wyzszy priorytet niz krawedzie (ale nizszy niz UI -100000)
        return glm::length(worldPos - Camera::Get().position) + VERTEX_PRIORITY_OFFSET;
    }
};

class ClickZoneEdge : public ClickZone {
public:
    Var3* p1 = nullptr;
    Var3* p2 = nullptr;
    float hitPadding = 6.5f; // dodatkowy margines w pikselach poza polowa EdgeThickness

    ClickZoneEdge() = default;
    ClickZoneEdge(Var3* a, Var3* b, float padding = 4.5f)
        : p1(a), p2(b), hitPadding(padding) {}

    bool isClicked(float iX, float iY) override {
        if (!p1 || !p2) return false;

        const Camera& cam = Camera::Get();
        glm::vec3 worldA(
            static_cast<float>(p1->x.val()),
            static_cast<float>(p1->y.val()),
            static_cast<float>(p1->z.val())
        );
        glm::vec3 worldB(
            static_cast<float>(p2->x.val()),
            static_cast<float>(p2->y.val()),
            static_cast<float>(p2->z.val())
        );

        glm::vec2 scrA(0.0f), scrB(0.0f);
        float wA = 0.0f, wB = 0.0f;
        if (!cam.projectSegmentToScreen(worldA, worldB, scrA, scrB, &wA, &wB)) {
            return false;
        }

        const glm::vec2 mouse(iX, iY);
        const glm::vec2 ab = scrB - scrA;
        const float abLenSq = glm::dot(ab, ab);
        float t = 0.0f;
        if (abLenSq > 1e-6f) {
            t = std::clamp(glm::dot(mouse - scrA, ab) / abLenSq, 0.0f, 1.0f);
        }

        const glm::vec2 closest = scrA + t * ab;
        const glm::vec2 diff = mouse - closest;
        const float halfHitW = GS::Get().EdgeThickness * 0.5f + hitPadding;
        if (glm::dot(diff, diff) > halfHitW * halfHitW) {
            return false;
        }

        // Interpolacja perspektywicznie poprawna punktu 3D pod kursorem dla dokladnego priorytetu glebi
        const float invW = (1.0f - t) / wA + t / wB;
        const float w = (invW > 1e-6f) ? (1.0f / invW) : wA;
        const glm::vec3 hitWorld = w * (((1.0f - t) / wA) * worldA + (t / wB) * worldB);
        lastHitDepth = glm::length(hitWorld - cam.position);
        return true;
    }

    float getClickPriority() const override {
        return lastHitDepth;
    }

private:
    float lastHitDepth = std::numeric_limits<float>::max();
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

    void UnClickAll() {
        // Kopia zbioru na wypadek modyfikacji stref wewnatrz UnClick()
        std::vector<ClickZone*> snapshot(set.begin(), set.end());
        for (ClickZone* Z : snapshot) {
            if (Z && Z->target) {
                Z->target->UnClick();
            }
        }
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

        UnClickAll();
    }

private:
    std::unordered_set<ClickZone*> set;
    ClickManager() = default;

    ClickManager(const ClickManager&) = delete;
    ClickManager& operator=(const ClickManager&) = delete;
};
