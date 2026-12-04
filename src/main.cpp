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

	Vertex p2(1, 2, 3);
	Vertex p1(0, 0, 0);

	Edge edge;
	edge.p1 = &p1;
	edge.p2 = &p2;

	std::cout<<edge.length().val()<<"\n";

	std::string input;
	while (true) {

		std::getline(std::cin, input);
		Var a;
		a.genFromText(input);

		std::cout << a.val() << "\n";;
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
