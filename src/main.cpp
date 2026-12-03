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
	std::string input;
	while (true) {

		std::getline(std::cin, input);
		Var a;
		a.genFromText(input);

		std::getline(std::cin, input);
		Var b;
		b.genFromText(input);

		Var c = a + b;
		std::cout << c.val() << "\n";;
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
