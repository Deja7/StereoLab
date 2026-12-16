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
    sf::Color VertexColorActive = sf::Color(205, 165, 40, 255);
    sf::Color EdgeColor = sf::Color(225, 235, 255, 255);
    sf::Color EdgeColorActive = sf::Color(175, 175, 205, 255);
    sf::Color FaceColor = sf::Color(70, 145, 235, 200);
    sf::Color FaceColorActive = sf::Color(40, 115, 205, 200);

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

    // Uklad wspolrzednych (osie X, Y, Z + kreski co 1 jednostke) i nieskonczona siatka
    sf::Color AxisXColor = sf::Color(235, 75, 75, 255);
    sf::Color AxisYColor = sf::Color(75, 215, 105, 255);
    sf::Color AxisZColor = sf::Color(80, 150, 255, 255);
    float AxisThickness = 2.5f;         // grubosc glownych osi w pikselach
    float AxisTickThickness = 1.5f;     // grubosc kresek podzialki w pikselach
    float AxisTickHalfLength = 0.08f;   // polowa dlugosci kreski podzialki w jednostkach swiata

    sf::Color GridColor = sf::Color(190, 205, 230, 95); // kolor i alpha siatki w dodatnim oktancie
    float GridLineWidth = 1.0f;                         // grubosc linii siatki w pikselach
    float GridNegativeAlphaScale = 0.35f;               // przygaszenie siatki w ujemnych oktantach (0..1)
    float GridFadeDistance = 30.0f;                     // odleglosc wygaszania nieskonczonej siatki i osi

    // Tooltipy
    sf::Color TooltipTextColor = sf::Color(245, 248, 255, 255);
    sf::Color TooltipBgColor = sf::Color(15, 20, 38, 195);
    sf::Color TooltipBorderColor = sf::Color(160, 185, 225, 110);
    float TooltipPaddingX = 12.0f;
    float TooltipPaddingY = 7.0f;
    float TooltipCornerRadius = 9.0f;

private:
    GS() = default;

    GS(const GS&) = delete;
    GS& operator=(const GS&) = delete;
};
