#include "solids/Solid3D.hpp"
#include "tasks/Task.hpp"
#include "tasks/TaskValidator.hpp"
#include "render/window.h"
#include "utility/num.h"
#include "solids/solid.h"
#include "control/tools.h"
#include <SFML/Graphics.hpp>
#include <iostream>

static void setupInterface(Window& W) {
	auto& ui = Interface::Get();
	ui.clear();

	// Grupa widoku (przelaczniki ON/OFF)
	ui.addToggle("Grid", 50.0f, 50.0f, TOOLGROUP_VIEW, W.drawGrid, [&W](bool on) {
		W.drawGrid = on;
	});
	ui.addToggle("Arrows", 50.0f, 125.0f, TOOLGROUP_VIEW, W.drawCords, [&W](bool on) {
		W.drawCords = on;
	});
	ui.addToggle("Faces", 50.0f, 200.0f, TOOLGROUP_VIEW, !W.Wireframe, [&W](bool on) {
		W.Wireframe = !on;
	});

	// Grupa narzedzi roboczych (wzajemnie wykluczajace sie Radio)
	ui.addRadio("Select", 50.0f, 320.0f, TOOLGROUP_TOOLS, true, [](bool) {
		std::cout << "[Tool] Select\n";
	});
	ui.addRadio("Length", 50.0f, 395.0f, TOOLGROUP_TOOLS, false, [](bool) {
		std::cout << "[Tool] Length\n";
	});
	ui.addRadio("Angle", 50.0f, 470.0f, TOOLGROUP_TOOLS, false, [](bool) {
		std::cout << "[Tool] Angle\n";
	});

	ui.hideAll();
	ui.enableGroup(TOOLGROUP_VIEW);
	ui.enableGroup(TOOLGROUP_TOOLS);
}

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

	setupInterface(W);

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
