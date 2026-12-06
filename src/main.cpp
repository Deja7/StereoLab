#include "solids/Solid3D.hpp"
#include "tasks/Task.hpp"
#include "tasks/TaskValidator.hpp"
#include "render/window.h"
#include "utility/num.h"
#include "solids/solid.h"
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
	
	while (true) {
		cube.draw();

		W.draw();

		W.handleEvents();
	}

	return 0;
}
