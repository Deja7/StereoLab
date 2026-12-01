#pragma once
#define GS GlobalSettings

#include "utility/v2d.h"
class GS
{
public:
    static GS& Get()
    {
        static GS instance;
        return instance;
    }
    //Notatka dla reszty zespo³u - dopisujcie tutaj swoje globalne zmienne

    v2d ScreenRes = v2d(1280, 720);
    sf::Color BackgroundColor = sf::Color(10, 10, 23);

private:
    GS() = default;

    GS(const GS&) = delete;
    GS& operator=(const GS&) = delete;
};