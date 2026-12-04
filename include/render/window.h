#pragma once
#include <SFML/Graphics.hpp>
#include <queue>
#include "utility/v2d.h"
#include "utility/globalSettings.h"
#include "render/rendertask.h"
class Window {
public:
	sf::RenderWindow RW;

	std::priority_queue<RenderTask*> tasks;

	Window() {}
	void init() {
		RW.create(sf::VideoMode(GS::Get().ScreenRes.x, GS::Get().ScreenRes.y), "StereoLab");
		RW.clear(GS::Get().BackgroundColor);
		RW.display();
	}

	void handleEvents() {
		sf::Event event;
		while (RW.pollEvent(event)) {
			if (event.type == sf::Event::Closed)
				RW.close();
		}
	}

	void draw() {
		while (!tasks.empty()) {
			RenderTask* current = tasks.top();
			tasks.pop();

			

		}

	}

	void Display() {
		RW.clear(GS::Get().BackgroundColor);
		draw();
		RW.display();
	}
};