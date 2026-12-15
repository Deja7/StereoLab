#include "solids/Solid3D.hpp"
#include "tasks/Task.hpp"
#include "tasks/TaskValidator.hpp"
#include "render/window.h"
#include "utility/num.h"
#include "solids/solid.h"
#include "control/tools.h"
#include <SFML/Graphics.hpp>
#include <iostream>

int main() {
	//NP::Whole tmp(3);
	//std::cout << tmp.strValue();


	Solid cube;
	cube.genPyramid();

	//std::string input;
	//while (true) {
	//
	//	std::getline(std::cin, input);
	//	Var a;
	//	a.genFromText(input);
	//
	//	std::cout << a.val() << "\n";;
	//}

	Window W;
	W.init();

	Interface::Get().hideAll();

	sf::Clock clock;
	while (W.RW.isOpen()) {
		float dt = clock.restart().asSeconds();

		W.handleEvents();
		Camera::Get().update(dt, W.RW);

		Interface::Get().drawEnabled();
		cube.draw();
		W.Display();
	}

	return 0;
}
