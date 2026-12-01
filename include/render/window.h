#pragma once
#include <SFML/Graphics.hpp>
#include "utility/v2d.h"
#include "utility/globalSettings.h"
class Window {
public:
	sf::RenderWindow RW;

	Window() {}
	void init() {
		RW.create(sf::VideoMode(GS::Get().ScreenRes.x, GS::Get().ScreenRes.y), "StereoLab");
		RW.clear(GS::Get().BackgroundColor);
		RW.display();
	}

	void handleEvents() {
		sf::Event event;
		while (RW.pollEvent(event)){
			if (event.type == sf::Event::Closed)
				RW.close();
		}
	}

	void reset() {
		RW.clear(GS::Get().BackgroundColor);
	}

	void display() {
		RW.display();
	}
};