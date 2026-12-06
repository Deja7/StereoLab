#pragma once
#include <SFML/Graphics.hpp>
#include <queue>
#include "utility/v2d.h"
#include "utility/globalSettings.h"
#include "render/rendertask.h"
#include "render/renderqueue.h"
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
		while (RW.pollEvent(event)) {
			if (event.type == sf::Event::Closed)
				RW.close();
		}
	}

	void drawSolid(RenderSolid* task) {

	}


	void draw() {
		while (!RQ::Get().queue.empty()) {
			RenderTask* current = RQ::Get().queue.top();
			RQ::Get().queue.pop();
			
			if (current->type == RT_SOLID) {
				//draw solid
				drawSolid((RenderSolid*)current);
			}
			
			delete current;
		}

	}

	void Display() {
		RW.clear(GS::Get().BackgroundColor);
		draw();
		RW.display();
	}
};