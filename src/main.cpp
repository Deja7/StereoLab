#include "solids/Solid3D.hpp"
#include "tasks/Task.hpp"
#include "tasks/TaskValidator.hpp"
#include "render/window.h"
#include "utility/num.h"
#include <SFML/Graphics.hpp>
#include <iostream>

int main() {
	//NP::Whole tmp(3);
	//std::cout << tmp.strValue();

	while (true) {
		std::string input;
		std::getline(std::cin, input);
		Var v;
		v.genFromText(input);
	}

	//Window W;
	//W.init();
	//
	//while (true) {
	//	W.reset();
	//	W.handleEvents();
	//	W.display();
	//}

	return 0;
}
