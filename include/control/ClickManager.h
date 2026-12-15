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
    virtual void UnClick() {}
};

class ClickZone {
public:
    virtual bool isClicked(float iX, float iY) { return false; }
    Clickable* target;
    bool testClick(float iX, float iY) {
        if (isClicked(iX, iY)) {
            target->OnClick();
            return true;
        }
        return false;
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
    ClickZoneVertex(Var* iX, Var* iY, Var* iZ, float r) :X(iX), Y(iY), Z(iZ), r(r) {}

    bool isClicked(float iX, float iY) {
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
        bool hitAnything = false;
        for (auto Z : set) 
            if (Z->testClick(x, y)) {
                hitAnything = true;
                return;
            }

        if (!hitAnything)
            for (auto Z : set)
                Z->target->UnClick();
    }

private:
    std::unordered_set<ClickZone*>set;
    ClickManager() = default;

    ClickManager(const ClickManager&) = delete;
    ClickManager& operator=(const ClickManager&) = delete;
};
