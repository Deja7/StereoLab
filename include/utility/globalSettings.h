#pragma once
#define GS GlobalSettings

#include <SFML/Graphics/Color.hpp>
#include "utility/vec.h"

class GS
{
public:
    static GS& Get()
    {
        static GS instance;
        return instance;
    }
    // Notatka dla reszty zespolu - dopisujcie tutaj swoje globalne zmienne

    v2d ScreenRes = v2d(1280, 720);
    sf::Color BackgroundColor = sf::Color(10, 10, 23, 255);

    // Kolory elementow bryly (FaceColor wykorzystuje kanal alpha do polprzezroczystosci)
    sf::Color VertexColor = sf::Color(255, 215, 90, 255);
    sf::Color EdgeColor = sf::Color(225, 235, 255, 255);
    sf::Color FaceColor = sf::Color(70, 145, 235, 200);

    // Rozmiary elementow bryly
    float VertexRadius = 0.06f;   // promien kola punktu w jednostkach swiata (maleje z odlegloscia od kamery)
    float EdgeThickness = 3.0f;   // grubosc krawedzi w pikselach

    // Oswietlenie
    v3d LightDirection = v3d(0.0f, -1.0f, 0.0f); // swiatlo padajace z gory w dol
    float AmbientLight = 0.30f;                  // lekkie swiatlo otoczenia

    // Kamera
    float CameraMoveSpeed = 3.5f;
    float CameraMouseSensitivity = 0.003f;
    float CameraNearPlane = 0.1f;
    float CameraFarPlane = 1000.0f;

private:
    GS() = default;

    GS(const GS&) = delete;
    GS& operator=(const GS&) = delete;
};
