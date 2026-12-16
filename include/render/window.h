#pragma once
#include <glad/glad.h>
#include <SFML/Graphics.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <queue>
#include <vector>
#include "utility/vec.h"
#include "utility/globalSettings.h"
#include "utility/texLib.h"
#include "render/rendertask.h"
#include "render/renderqueue.h"
#include "render/cam.h"
#include "solids/solid.h"

class Window {
public:
	sf::RenderWindow RW;
	bool Wireframe = false;
	bool drawGrid = true;
	bool drawCords = true;

	sf::Font font;

	Window() = default;

	~Window() {
		cleanupGL();
	}

	void init() {
		sf::ContextSettings settings;
		settings.depthBits = 24;
		settings.stencilBits = 8;
		settings.antialiasingLevel = 4;
		settings.majorVersion = 3;
		settings.minorVersion = 3;
		settings.attributeFlags = sf::ContextSettings::Default;

		RW.create(
			sf::VideoMode(
				static_cast<unsigned int>(GS::Get().ScreenRes.x),
				static_cast<unsigned int>(GS::Get().ScreenRes.y)
			),
			"StereoLab",
			sf::Style::Default,
			settings
		);
		RW.setVerticalSyncEnabled(true);
		RW.setActive(true);

		if (!gladLoadGL()) {
			std::cerr << "[OpenGL] Nie udalo sie zaladowac funkcji OpenGL (GLAD)!\n";
			return;
		}

		glViewport(0, 0, static_cast<GLsizei>(RW.getSize().x), static_cast<GLsizei>(RW.getSize().y));
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glEnable(GL_MULTISAMPLE);

		initShadersAndBuffers();

		const sf::Color& bg = GS::Get().BackgroundColor;
		glClearColor(bg.r / 255.0f, bg.g / 255.0f, bg.b / 255.0f, bg.a / 255.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		RW.display();

		font.loadFromFile("C:/Windows/Fonts/DejaVuSans.ttf");
	}

	void handleEvents() {
		sf::Event event;
		while (RW.pollEvent(event)) {
			if (event.type == sf::Event::Closed) {
				RW.close();
			}
			else if (event.type == sf::Event::Resized) {
				const float w = static_cast<float>(event.size.width);
				const float h = static_cast<float>(event.size.height);
				glViewport(0, 0, static_cast<GLsizei>(event.size.width), static_cast<GLsizei>(event.size.height));
				RW.setView(sf::View(sf::FloatRect(0.0f, 0.0f, w, h)));
				GS::Get().ScreenRes = v2d(w, h);
			}
			else if (event.type == sf::Event::MouseButtonPressed) {
				if (event.mouseButton.button == sf::Mouse::Left) {
					float mx = sf::Mouse::getPosition(RW).x;
					float my = sf::Mouse::getPosition(RW).y;
					CM::Get().Run(mx, my);
				}
			}
		}
	}

	void drawSolid(RenderSolid* task) {
		if (!glReady || !task || !task->solid) return;

		Solid* solid = task->solid;
		const sf::Vector2u winSize = RW.getSize();
		if (winSize.x == 0 || winSize.y == 0) return;

		const float aspect = static_cast<float>(winSize.x) / static_cast<float>(winSize.y);
		const glm::vec2 viewport(static_cast<float>(winSize.x), static_cast<float>(winSize.y));

		Camera& cam = Camera::Get();
		const glm::mat4 view = cam.getViewMatrix();
		const glm::mat4 proj = cam.getProjectionMatrix(aspect);
		const glm::mat4 vp = proj * view;

		// 1. Sciany (pomijane w trybie Wireframe)
		if (!Wireframe && !solid->faces.empty()) {
			drawFaces(solid, vp, cam.position);
		}

		// 2. Krawedzie (linie o grubosci z GlobalSettings::EdgeThickness)
		if (!solid->edges.empty()) {
			drawEdges(solid, view, vp, viewport);
		}

		// 3. Wierzcholki (kola skalowane perspektywicznie z odlegloscia od kamery)
		if (!solid->vertices.empty()) {
			drawVertices(solid, view, vp, cam);
		}
	}

	void drawTooltip(RenderTooltip* task) {
		if (!task) return;
		const sf::Vector2u winSize = RW.getSize();
		if (winSize.x == 0 || winSize.y == 0) return;

		glUseProgram(0);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		RW.pushGLStates();
		RW.setView(sf::View(sf::FloatRect(
			0.0f, 0.0f,
			static_cast<float>(winSize.x),
			static_cast<float>(winSize.y)
		)));

		sf::Text sftext;
		sftext.setString(task->text);
		sftext.setFont(font);
		const sf::FloatRect bounds = sftext.getLocalBounds();
		sftext.setOrigin(bounds.left + bounds.width * 0.5f, bounds.top + bounds.height * 0.5f);
		sftext.setPosition(task->x, task->y + 20.0f);
		RW.draw(sftext);

		RW.popGLStates();
		glViewport(0, 0, static_cast<GLsizei>(winSize.x), static_cast<GLsizei>(winSize.y));
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	void drawIcon(RenderIcon* task) {
		if (!task || task->tex.empty() || task->size <= 0.0f) return;
		const sf::Vector2u winSize = RW.getSize();
		if (winSize.x == 0 || winSize.y == 0) return;

		glUseProgram(0);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		RW.pushGLStates();
		RW.setView(sf::View(sf::FloatRect(
			0.0f, 0.0f,
			static_cast<float>(winSize.x),
			static_cast<float>(winSize.y)
		)));

		// Rysowanie od konca wektora: elementy o nizszym indeksie rysuja sie pozniej (na wierzchu)
		for (auto it = task->tex.rbegin(); it != task->tex.rend(); ++it) {
			const sf::Texture* texture = TexLib::Get().get(*it);
			if (!texture) continue;

			const sf::Vector2u texSize = texture->getSize();
			if (texSize.x == 0 || texSize.y == 0) continue;

			sf::Sprite sprite(*texture);
			sprite.setOrigin(static_cast<float>(texSize.x) * 0.5f, static_cast<float>(texSize.y) * 0.5f);
			sprite.setScale(
				task->size / static_cast<float>(texSize.x),
				task->size / static_cast<float>(texSize.y)
			);
			sprite.setPosition(task->x, task->y);
			RW.draw(sprite);
		}

		RW.popGLStates();
		glViewport(0, 0, static_cast<GLsizei>(winSize.x), static_cast<GLsizei>(winSize.y));
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	void draw() {
		while (!RQ::Get().queue.empty()) {
			RenderTask* current = RQ::Get().queue.top();
			RQ::Get().queue.pop();

			if (current->type == RT_SOLID) {
				drawSolid(static_cast<RenderSolid*>(current));
			}
			else if (current->type == RT_TOOLTIP) {
				drawTooltip(static_cast<RenderTooltip*>(current));
			}
			else if (current->type == RT_ICON) {
				drawIcon(static_cast<RenderIcon*>(current));
			}


			delete current;
		}
	}

	void Display() {
		if (!RW.isOpen()) return;
		RW.setActive(true);

		const sf::Color& bg = GS::Get().BackgroundColor;
		glClearColor(bg.r / 255.0f, bg.g / 255.0f, bg.b / 255.0f, bg.a / 255.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		drawCoordinateSystem();
		draw();

		RW.display();
	}

private:
	struct FaceVertex {
		glm::vec3 pos;
		glm::vec3 normal;
		glm::vec4 color;
	};

	struct EdgeQuadVertex {
		glm::vec3 posA;
		glm::vec3 posB;
		glm::vec2 quad; // x: 0 (A) / 1 (B), y: -1 / +1
		glm::vec4 color;
	};

	struct PointQuadVertex {
		glm::vec3 center;
		glm::vec2 corner; // (-1,-1) .. (1,1)
		glm::vec4 color;
	};

	struct AxisQuadVertex {
		glm::vec3 posA;
		glm::vec3 posB;
		glm::vec2 quad; // x: 0 (A) / 1 (B), y: -1 / +1
		glm::vec4 color;
		float thickness;
	};

	struct GridQuadVertex {
		glm::vec3 pos;
		glm::vec3 normal;
		glm::vec2 gridCoord;
	};

	bool glReady = false;
	GLuint faceProgram = 0;
	GLuint edgeProgram = 0;
	GLuint vertexProgram = 0;
	GLuint axisProgram = 0;
	GLuint gridProgram = 0;

	GLuint faceVAO = 0, faceVBO = 0;
	GLuint edgeVAO = 0, edgeVBO = 0;
	GLuint vertexVAO = 0, vertexVBO = 0;
	GLuint axisVAO = 0, axisVBO = 0;
	GLuint gridVAO = 0, gridVBO = 0;

	static glm::vec4 toGlmColor(const sf::Color& c) {
		return glm::vec4(c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f);
	}

	static glm::vec3 toGlmPos(const Vertex* v) {
		return glm::vec3(
			static_cast<float>(v->x.val()),
			static_cast<float>(v->y.val()),
			static_cast<float>(v->z.val())
		);
	}

	static GLuint compileShader(GLenum type, const char* src) {
		GLuint shader = glCreateShader(type);
		glShaderSource(shader, 1, &src, nullptr);
		glCompileShader(shader);

		GLint ok = 0;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
		if (!ok) {
			char log[512];
			glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
			std::cerr << "[OpenGL] Blad kompilacji shadera: " << log << "\n";
		}
		return shader;
	}

	static GLuint linkProgram(const char* vsSrc, const char* fsSrc) {
		GLuint vs = compileShader(GL_VERTEX_SHADER, vsSrc);
		GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSrc);

		GLuint prog = glCreateProgram();
		glAttachShader(prog, vs);
		glAttachShader(prog, fs);
		glLinkProgram(prog);

		GLint ok = 0;
		glGetProgramiv(prog, GL_LINK_STATUS, &ok);
		if (!ok) {
			char log[512];
			glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
			std::cerr << "[OpenGL] Blad linkowania programu: " << log << "\n";
		}

		glDeleteShader(vs);
		glDeleteShader(fs);
		return prog;
	}

	void initShadersAndBuffers() {
		// Shader scian: kierunkowe swiatlo z gory w dol (0, -1, 0) + dot product normalnej + ambient + alpha
		const char* faceVS = R"(#version 330 core
			layout (location = 0) in vec3 aPos;
			layout (location = 1) in vec3 aNormal;
			layout (location = 2) in vec4 aColor;
			uniform mat4 uVP;
			out vec3 vNormal;
			out vec4 vColor;
			void main() {
				vNormal = aNormal;
				vColor = aColor;
				gl_Position = uVP * vec4(aPos, 1.0);
			}
		)";
		const char* faceFS = R"(#version 330 core
			in vec3 vNormal;
			in vec4 vColor;
			uniform vec3 uLightDir;
			uniform float uAmbient;
			out vec4 FragColor;
			void main() {
				vec3 n = normalize(vNormal);
				vec3 toLight = normalize(-uLightDir);
				float ndotl = dot(n, toLight);
				float diff = clamp(ndotl * 0.5 + 0.5, 0.0, 1.0);
				float shade = mix(uAmbient, 1.0, diff);
				FragColor = vec4(vColor.rgb * shade, vColor.a);
			}
		)";

		// Shader krawedzi: rozszerzanie odcinka w przestrzeni ekranu na quad o dokladnej grubosci w pikselach
		const char* edgeVS = R"(#version 330 core
			layout (location = 0) in vec3 aPosA;
			layout (location = 1) in vec3 aPosB;
			layout (location = 2) in vec2 aQuad;
			layout (location = 3) in vec4 aColor;
			uniform mat4 uVP;
			uniform vec2 uViewport;
			uniform float uThickness;
			out vec4 vColor;
			void main() {
				vColor = aColor;
				vec4 clipA = uVP * vec4(aPosA, 1.0);
				vec4 clipB = uVP * vec4(aPosB, 1.0);
				vec2 ndcA = clipA.xy / clipA.w;
				vec2 ndcB = clipB.xy / clipB.w;
				vec2 scrA = ndcA * uViewport * 0.5;
				vec2 scrB = ndcB * uViewport * 0.5;
				vec2 delta = scrB - scrA;
				float len = length(delta);
				vec2 dir = (len > 1e-5) ? (delta / len) : vec2(1.0, 0.0);
				vec2 perp = vec2(-dir.y, dir.x);
				vec2 offsetNdc = perp * aQuad.y * (uThickness * 0.5) / (uViewport * 0.5);
				vec4 clip = mix(clipA, clipB, aQuad.x);
				clip.xy += offsetNdc * clip.w;
				clip.z -= 0.0002 * clip.w;
				gl_Position = clip;
			}
		)";
		const char* edgeFS = R"(#version 330 core
			in vec4 vColor;
			out vec4 FragColor;
			void main() {
				FragColor = vColor;
			}
		)";

		// Shader wierzcholkow: billboard skierowany do kamery z kolem antyaliasowanym w fragment shaderze
		const char* vertexVS = R"(#version 330 core
			layout (location = 0) in vec3 aCenter;
			layout (location = 1) in vec2 aCorner;
			layout (location = 2) in vec4 aColor;
			uniform mat4 uVP;
			uniform vec3 uCamRight;
			uniform vec3 uCamUp;
			uniform float uRadius;
			out vec2 vLocalUV;
			out vec4 vColor;
			void main() {
				vLocalUV = aCorner;
				vColor = aColor;
				vec3 worldPos = aCenter + (uCamRight * aCorner.x + uCamUp * aCorner.y) * uRadius;
				vec4 clip = uVP * vec4(worldPos, 1.0);
				clip.z -= 0.0005 * clip.w;
				gl_Position = clip;
			}
		)";
		const char* vertexFS = R"(#version 330 core
			in vec2 vLocalUV;
			in vec4 vColor;
			out vec4 FragColor;
			void main() {
				float dist = length(vLocalUV);
				if (dist > 1.0) discard;
				float aa = fwidth(dist);
				float alpha = 1.0 - smoothstep(1.0 - aa, 1.0, dist);
				FragColor = vec4(vColor.rgb, vColor.a * alpha);
			}
		)";

		// Shader osi i kresek podzialki: grube linie w przestrzeni ekranu + kolor per odcinek + wygaszanie z odlegloscia
		const char* axisVS = R"(#version 330 core
			layout (location = 0) in vec3 aPosA;
			layout (location = 1) in vec3 aPosB;
			layout (location = 2) in vec2 aQuad;
			layout (location = 3) in vec4 aColor;
			layout (location = 4) in float aThickness;
			uniform mat4 uVP;
			uniform vec2 uViewport;
			out vec4 vColor;
			out vec3 vWorldPos;
			void main() {
				vColor = aColor;
				vWorldPos = mix(aPosA, aPosB, aQuad.x);
				vec4 clipA = uVP * vec4(aPosA, 1.0);
				vec4 clipB = uVP * vec4(aPosB, 1.0);
				vec2 ndcA = clipA.xy / clipA.w;
				vec2 ndcB = clipB.xy / clipB.w;
				vec2 scrA = ndcA * uViewport * 0.5;
				vec2 scrB = ndcB * uViewport * 0.5;
				vec2 delta = scrB - scrA;
				float len = length(delta);
				vec2 dir = (len > 1e-5) ? (delta / len) : vec2(1.0, 0.0);
				vec2 perp = vec2(-dir.y, dir.x);
				vec2 offsetNdc = perp * aQuad.y * (aThickness * 0.5) / (uViewport * 0.5);
				vec4 clip = mix(clipA, clipB, aQuad.x);
				clip.xy += offsetNdc * clip.w;
				gl_Position = clip;
			}
		)";
		const char* axisFS = R"(#version 330 core
			in vec4 vColor;
			in vec3 vWorldPos;
			uniform vec3 uCamPos;
			uniform float uFadeDist;
			out vec4 FragColor;
			void main() {
				float dist = length(vWorldPos - uCamPos);
				float fade = 1.0 - smoothstep(uFadeDist * 0.55, uFadeDist, dist);
				float alpha = vColor.a * fade;
				if (alpha <= 0.005) discard;
				FragColor = vec4(vColor.rgb, alpha);
			}
		)";

		// Shader nieskonczonej siatki na 3 plaszczyznach (XY, XZ, YZ) z fwidth() i discard poza liniami
		const char* gridVS = R"(#version 330 core
			layout (location = 0) in vec3 aPos;
			layout (location = 1) in vec3 aNormal;
			layout (location = 2) in vec2 aGridCoord;
			uniform mat4 uVP;
			out vec3 vWorldPos;
			out vec3 vPlaneNormal;
			out vec2 vGridCoord;
			void main() {
				vWorldPos = aPos;
				vPlaneNormal = aNormal;
				vGridCoord = aGridCoord;
				gl_Position = uVP * vec4(aPos, 1.0);
			}
		)";
		const char* gridFS = R"(#version 330 core
			in vec3 vWorldPos;
			in vec3 vPlaneNormal;
			in vec2 vGridCoord;
			uniform vec3 uCamPos;
			uniform vec4 uGridColor;
			uniform float uGridLineWidth;
			uniform float uGridNegativeAlphaScale;
			uniform float uFadeDist;
			uniform int uSkipAxes;
			out vec4 FragColor;
			void main() {
				vec2 fw = max(fwidth(vGridCoord), vec2(1e-5));
				vec2 grid = abs(fract(vGridCoord - 0.5) - 0.5) / fw;

				float halfW = max(uGridLineWidth * 0.5, 0.5);
				float lineX = (1.0 - smoothstep(halfW - 0.5, halfW + 0.5, grid.x)) * (1.0 - smoothstep(0.18, 0.5, fw.x));
				float lineY = (1.0 - smoothstep(halfW - 0.5, halfW + 0.5, grid.y)) * (1.0 - smoothstep(0.18, 0.5, fw.y));
				float lineAlpha = max(lineX, lineY);

				// Pomijamy linie dokladnie na glownych osiach X, Y, Z, gdy osie sa wlaczone
				if (uSkipAxes != 0) {
					vec2 axisDistPx = abs(vGridCoord) / fw;
					if (min(axisDistPx.x, axisDistPx.y) < halfW + 1.0) {
						discard;
					}
				}

				if (lineAlpha <= 0.001) {
					discard;
				}

				bool isPositiveOctant = (vWorldPos.x >= -0.001 && vWorldPos.y >= -0.001 && vWorldPos.z >= -0.001);
				float octantFactor = isPositiveOctant ? 1.0 : uGridNegativeAlphaScale;

				float distToCam = length(vWorldPos - uCamPos);
				float distFade = 1.0 - smoothstep(uFadeDist * 0.35, uFadeDist, distToCam);

				vec3 viewDir = normalize(uCamPos - vWorldPos);
				float angleFade = smoothstep(0.04, 0.22, abs(dot(viewDir, normalize(vPlaneNormal))));

				float finalAlpha = uGridColor.a * lineAlpha * octantFactor * distFade * angleFade;
				if (finalAlpha <= 0.005) {
					discard;
				}

				FragColor = vec4(uGridColor.rgb, finalAlpha);
			}
		)";

		faceProgram = linkProgram(faceVS, faceFS);
		edgeProgram = linkProgram(edgeVS, edgeFS);
		vertexProgram = linkProgram(vertexVS, vertexFS);
		axisProgram = linkProgram(axisVS, axisFS);
		gridProgram = linkProgram(gridVS, gridFS);

		// VAO / VBO dla scian
		glGenVertexArrays(1, &faceVAO);
		glGenBuffers(1, &faceVBO);
		glBindVertexArray(faceVAO);
		glBindBuffer(GL_ARRAY_BUFFER, faceVBO);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(FaceVertex), reinterpret_cast<void*>(offsetof(FaceVertex, pos)));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(FaceVertex), reinterpret_cast<void*>(offsetof(FaceVertex, normal)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(FaceVertex), reinterpret_cast<void*>(offsetof(FaceVertex, color)));

		// VAO / VBO dla krawedzi
		glGenVertexArrays(1, &edgeVAO);
		glGenBuffers(1, &edgeVBO);
		glBindVertexArray(edgeVAO);
		glBindBuffer(GL_ARRAY_BUFFER, edgeVBO);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(EdgeQuadVertex), reinterpret_cast<void*>(offsetof(EdgeQuadVertex, posA)));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(EdgeQuadVertex), reinterpret_cast<void*>(offsetof(EdgeQuadVertex, posB)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(EdgeQuadVertex), reinterpret_cast<void*>(offsetof(EdgeQuadVertex, quad)));
		glEnableVertexAttribArray(3);
		glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(EdgeQuadVertex), reinterpret_cast<void*>(offsetof(EdgeQuadVertex, color)));

		// VAO / VBO dla wierzcholkow
		glGenVertexArrays(1, &vertexVAO);
		glGenBuffers(1, &vertexVBO);
		glBindVertexArray(vertexVAO);
		glBindBuffer(GL_ARRAY_BUFFER, vertexVBO);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(PointQuadVertex), reinterpret_cast<void*>(offsetof(PointQuadVertex, center)));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(PointQuadVertex), reinterpret_cast<void*>(offsetof(PointQuadVertex, corner)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(PointQuadVertex), reinterpret_cast<void*>(offsetof(PointQuadVertex, color)));

		// VAO / VBO dla osi i kresek podzialki
		glGenVertexArrays(1, &axisVAO);
		glGenBuffers(1, &axisVBO);
		glBindVertexArray(axisVAO);
		glBindBuffer(GL_ARRAY_BUFFER, axisVBO);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(AxisQuadVertex), reinterpret_cast<void*>(offsetof(AxisQuadVertex, posA)));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(AxisQuadVertex), reinterpret_cast<void*>(offsetof(AxisQuadVertex, posB)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(AxisQuadVertex), reinterpret_cast<void*>(offsetof(AxisQuadVertex, quad)));
		glEnableVertexAttribArray(3);
		glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(AxisQuadVertex), reinterpret_cast<void*>(offsetof(AxisQuadVertex, color)));
		glEnableVertexAttribArray(4);
		glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(AxisQuadVertex), reinterpret_cast<void*>(offsetof(AxisQuadVertex, thickness)));

		// VAO / VBO dla nieskonczonej siatki 3 plaszczyzn
		glGenVertexArrays(1, &gridVAO);
		glGenBuffers(1, &gridVBO);
		glBindVertexArray(gridVAO);
		glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GridQuadVertex), reinterpret_cast<void*>(offsetof(GridQuadVertex, pos)));
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GridQuadVertex), reinterpret_cast<void*>(offsetof(GridQuadVertex, normal)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(GridQuadVertex), reinterpret_cast<void*>(offsetof(GridQuadVertex, gridCoord)));

		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glReady = true;
	}

	void cleanupGL() {
		if (!glReady) return;
		if (RW.isOpen()) {
			RW.setActive(true);
			if (faceVBO) glDeleteBuffers(1, &faceVBO);
			if (faceVAO) glDeleteVertexArrays(1, &faceVAO);
			if (edgeVBO) glDeleteBuffers(1, &edgeVBO);
			if (edgeVAO) glDeleteVertexArrays(1, &edgeVAO);
			if (vertexVBO) glDeleteBuffers(1, &vertexVBO);
			if (vertexVAO) glDeleteVertexArrays(1, &vertexVAO);
			if (axisVBO) glDeleteBuffers(1, &axisVBO);
			if (axisVAO) glDeleteVertexArrays(1, &axisVAO);
			if (gridVBO) glDeleteBuffers(1, &gridVBO);
			if (gridVAO) glDeleteVertexArrays(1, &gridVAO);
			if (faceProgram) glDeleteProgram(faceProgram);
			if (edgeProgram) glDeleteProgram(edgeProgram);
			if (vertexProgram) glDeleteProgram(vertexProgram);
			if (axisProgram) glDeleteProgram(axisProgram);
			if (gridProgram) glDeleteProgram(gridProgram);
		}
		faceVBO = faceVAO = edgeVBO = edgeVAO = vertexVBO = vertexVAO = 0;
		axisVBO = axisVAO = gridVBO = gridVAO = 0;
		faceProgram = edgeProgram = vertexProgram = axisProgram = gridProgram = 0;
		glReady = false;
	}

	void drawCoordinateSystem() {
		if (!glReady || (!drawGrid && !drawCords)) return;
		const sf::Vector2u winSize = RW.getSize();
		if (winSize.x == 0 || winSize.y == 0) return;

		const float aspect = static_cast<float>(winSize.x) / static_cast<float>(winSize.y);
		const glm::vec2 viewport(static_cast<float>(winSize.x), static_cast<float>(winSize.y));

		Camera& cam = Camera::Get();
		const glm::mat4 view = cam.getViewMatrix();
		const glm::mat4 proj = cam.getProjectionMatrix(aspect);
		const glm::mat4 vp = proj * view;

		if (drawGrid) {
			drawInfiniteGrid(cam, vp);
		}
		if (drawCords) {
			drawCoordinateAxes(cam, view, vp, viewport);
		}
	}

	void drawInfiniteGrid(const Camera& cam, const glm::mat4& vp) {
		const float fadeDist = GS::Get().GridFadeDistance;
		const float R = fadeDist * 1.25f;
		const float cx = std::floor(cam.position.x);
		const float cy = std::floor(cam.position.y);
		const float cz = std::floor(cam.position.z);

		std::vector<GridQuadVertex> quads;
		quads.reserve(18);

		auto addPlane = [&](const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3,
			const glm::vec3& normal,
			const glm::vec2& uv0, const glm::vec2& uv1, const glm::vec2& uv2, const glm::vec2& uv3) {
			quads.push_back({ p0, normal, uv0 });
			quads.push_back({ p1, normal, uv1 });
			quads.push_back({ p2, normal, uv2 });

			quads.push_back({ p0, normal, uv0 });
			quads.push_back({ p2, normal, uv2 });
			quads.push_back({ p3, normal, uv3 });
		};

		// Plaszczyzna XZ (y = 0)
		if (std::abs(cam.position.y) < R) {
			glm::vec3 p0(cx - R, 0.0f, cz - R);
			glm::vec3 p1(cx + R, 0.0f, cz - R);
			glm::vec3 p2(cx + R, 0.0f, cz + R);
			glm::vec3 p3(cx - R, 0.0f, cz + R);
			addPlane(p0, p1, p2, p3, glm::vec3(0.0f, 1.0f, 0.0f),
				glm::vec2(p0.x, p0.z), glm::vec2(p1.x, p1.z), glm::vec2(p2.x, p2.z), glm::vec2(p3.x, p3.z));
		}

		// Plaszczyzna XY (z = 0)
		if (std::abs(cam.position.z) < R) {
			glm::vec3 p0(cx - R, cy - R, 0.0f);
			glm::vec3 p1(cx + R, cy - R, 0.0f);
			glm::vec3 p2(cx + R, cy + R, 0.0f);
			glm::vec3 p3(cx - R, cy + R, 0.0f);
			addPlane(p0, p1, p2, p3, glm::vec3(0.0f, 0.0f, 1.0f),
				glm::vec2(p0.x, p0.y), glm::vec2(p1.x, p1.y), glm::vec2(p2.x, p2.y), glm::vec2(p3.x, p3.y));
		}

		// Plaszczyzna YZ (x = 0)
		if (std::abs(cam.position.x) < R) {
			glm::vec3 p0(0.0f, cy - R, cz - R);
			glm::vec3 p1(0.0f, cy + R, cz - R);
			glm::vec3 p2(0.0f, cy + R, cz + R);
			glm::vec3 p3(0.0f, cy - R, cz + R);
			addPlane(p0, p1, p2, p3, glm::vec3(1.0f, 0.0f, 0.0f),
				glm::vec2(p0.y, p0.z), glm::vec2(p1.y, p1.z), glm::vec2(p2.y, p2.z), glm::vec2(p3.y, p3.z));
		}

		if (quads.empty()) return;

		const glm::vec4 gridColor = toGlmColor(GS::Get().GridColor);

		glDisable(GL_CULL_FACE);
		glDepthMask(GL_FALSE);

		glUseProgram(gridProgram);
		glUniformMatrix4fv(glGetUniformLocation(gridProgram, "uVP"), 1, GL_FALSE, glm::value_ptr(vp));
		glUniform3fv(glGetUniformLocation(gridProgram, "uCamPos"), 1, glm::value_ptr(cam.position));
		glUniform4fv(glGetUniformLocation(gridProgram, "uGridColor"), 1, glm::value_ptr(gridColor));
		glUniform1f(glGetUniformLocation(gridProgram, "uGridLineWidth"), GS::Get().GridLineWidth);
		glUniform1f(glGetUniformLocation(gridProgram, "uGridNegativeAlphaScale"), GS::Get().GridNegativeAlphaScale);
		glUniform1f(glGetUniformLocation(gridProgram, "uFadeDist"), fadeDist);
		glUniform1i(glGetUniformLocation(gridProgram, "uSkipAxes"), drawCords ? 1 : 0);

		glBindVertexArray(gridVAO);
		glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(quads.size() * sizeof(GridQuadVertex)), quads.data(), GL_DYNAMIC_DRAW);
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(quads.size()));

		glDepthMask(GL_TRUE);
		glBindVertexArray(0);
	}

	void drawCoordinateAxes(const Camera& cam, const glm::mat4& view, const glm::mat4& vp, const glm::vec2& viewport) {
		const float fadeDist = GS::Get().GridFadeDistance;
		const float extent = fadeDist * 1.15f;
		const float zNear = -GS::Get().CameraNearPlane - 0.001f;
		const float axisThick = GS::Get().AxisThickness;
		const float tickThick = GS::Get().AxisTickThickness;
		const float tickHalf = GS::Get().AxisTickHalfLength;

		const glm::vec4 colX = toGlmColor(GS::Get().AxisXColor);
		const glm::vec4 colY = toGlmColor(GS::Get().AxisYColor);
		const glm::vec4 colZ = toGlmColor(GS::Get().AxisZColor);

		std::vector<AxisQuadVertex> quads;
		quads.reserve(2048);

		auto pushSegment = [&](glm::vec3 pA, glm::vec3 pB, const glm::vec4& color, float thickness) {
			const float zA = (view * glm::vec4(pA, 1.0f)).z;
			const float zB = (view * glm::vec4(pB, 1.0f)).z;
			if (zA > zNear && zB > zNear) return;
			if (zA > zNear) {
				float t = (zNear - zA) / (zB - zA);
				pA = glm::mix(pA, pB, t);
			}
			else if (zB > zNear) {
				float t = (zNear - zB) / (zA - zB);
				pB = glm::mix(pB, pA, t);
			}

			quads.push_back({ pA, pB, glm::vec2(0.0f, -1.0f), color, thickness });
			quads.push_back({ pA, pB, glm::vec2(1.0f, -1.0f), color, thickness });
			quads.push_back({ pA, pB, glm::vec2(1.0f,  1.0f), color, thickness });

			quads.push_back({ pA, pB, glm::vec2(0.0f, -1.0f), color, thickness });
			quads.push_back({ pA, pB, glm::vec2(1.0f,  1.0f), color, thickness });
			quads.push_back({ pA, pB, glm::vec2(0.0f,  1.0f), color, thickness });
		};

		// Os X (y = 0, z = 0) + kreski co 1 jednostke
		if (std::hypot(cam.position.y, cam.position.z) < extent) {
			int minI = static_cast<int>(std::floor(cam.position.x - extent));
			int maxI = static_cast<int>(std::ceil(cam.position.x + extent));
			pushSegment(glm::vec3(static_cast<float>(minI), 0.0f, 0.0f),
				glm::vec3(static_cast<float>(maxI), 0.0f, 0.0f), colX, axisThick);
			for (int k = minI; k <= maxI; ++k) {
				if (k == 0) continue;
				float fk = static_cast<float>(k);
				pushSegment(glm::vec3(fk, -tickHalf, 0.0f), glm::vec3(fk, tickHalf, 0.0f), colX, tickThick);
				pushSegment(glm::vec3(fk, 0.0f, -tickHalf), glm::vec3(fk, 0.0f, tickHalf), colX, tickThick);
			}
		}

		// Os Y (x = 0, z = 0) + kreski co 1 jednostke
		if (std::hypot(cam.position.x, cam.position.z) < extent) {
			int minI = static_cast<int>(std::floor(cam.position.y - extent));
			int maxI = static_cast<int>(std::ceil(cam.position.y + extent));
			pushSegment(glm::vec3(0.0f, static_cast<float>(minI), 0.0f),
				glm::vec3(0.0f, static_cast<float>(maxI), 0.0f), colY, axisThick);
			for (int k = minI; k <= maxI; ++k) {
				if (k == 0) continue;
				float fk = static_cast<float>(k);
				pushSegment(glm::vec3(-tickHalf, fk, 0.0f), glm::vec3(tickHalf, fk, 0.0f), colY, tickThick);
				pushSegment(glm::vec3(0.0f, fk, -tickHalf), glm::vec3(0.0f, fk, tickHalf), colY, tickThick);
			}
		}

		// Os Z (x = 0, y = 0) + kreski co 1 jednostke
		if (std::hypot(cam.position.x, cam.position.y) < extent) {
			int minI = static_cast<int>(std::floor(cam.position.z - extent));
			int maxI = static_cast<int>(std::ceil(cam.position.z + extent));
			pushSegment(glm::vec3(0.0f, 0.0f, static_cast<float>(minI)),
				glm::vec3(0.0f, 0.0f, static_cast<float>(maxI)), colZ, axisThick);
			for (int k = minI; k <= maxI; ++k) {
				if (k == 0) continue;
				float fk = static_cast<float>(k);
				pushSegment(glm::vec3(-tickHalf, 0.0f, fk), glm::vec3(tickHalf, 0.0f, fk), colZ, tickThick);
				pushSegment(glm::vec3(0.0f, -tickHalf, fk), glm::vec3(0.0f, tickHalf, fk), colZ, tickThick);
			}
		}

		if (quads.empty()) return;

		glDisable(GL_CULL_FACE);
		glDepthMask(GL_TRUE);

		glUseProgram(axisProgram);
		glUniformMatrix4fv(glGetUniformLocation(axisProgram, "uVP"), 1, GL_FALSE, glm::value_ptr(vp));
		glUniform2fv(glGetUniformLocation(axisProgram, "uViewport"), 1, glm::value_ptr(viewport));
		glUniform3fv(glGetUniformLocation(axisProgram, "uCamPos"), 1, glm::value_ptr(cam.position));
		glUniform1f(glGetUniformLocation(axisProgram, "uFadeDist"), fadeDist);

		glBindVertexArray(axisVAO);
		glBindBuffer(GL_ARRAY_BUFFER, axisVBO);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(quads.size() * sizeof(AxisQuadVertex)), quads.data(), GL_DYNAMIC_DRAW);
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(quads.size()));
		glBindVertexArray(0);
	}

	void drawFaces(const Solid* solid, const glm::mat4& vp, const glm::vec3& camPos) {
		// Srodek bryly sluzy do upewnienia sie, ze normalne scian wskazuja na zewnatrz bryly
		glm::vec3 solidCenter(0.0f);
		int validVertCount = 0;
		for (const Vertex* v : solid->vertices) {
			if (!v) continue;
			solidCenter += toGlmPos(v);
			validVertCount++;
		}
		if (validVertCount > 0) {
			solidCenter /= static_cast<float>(validVertCount);
		}

		struct SortedFace {
			float distSq;
			std::vector<FaceVertex> tris;
		};
		std::vector<SortedFace> sortedFaces;
		sortedFaces.reserve(solid->faces.size());

		const glm::vec4 faceColor = toGlmColor(GS::Get().FaceColor);
		const glm::vec4 faceColorActive = toGlmColor(GS::Get().FaceColorActive);

		for (const Face* f : solid->faces) {
			if (!f || f->v.size() < 3) continue;

			std::vector<glm::vec3> pts;
			pts.reserve(f->v.size());
			glm::vec3 faceCenter(0.0f);
			for (const Vertex* v : f->v) {
				if (!v) continue;
				glm::vec3 p = toGlmPos(v);
				pts.push_back(p);
				faceCenter += p;
			}
			if (pts.size() < 3) continue;
			faceCenter /= static_cast<float>(pts.size());

			glm::vec3 normal = glm::cross(pts[1] - pts[0], pts[2] - pts[0]);
			float nLen = glm::length(normal);
			if (nLen < 1e-6f) continue;
			normal /= nLen;

			if (glm::dot(normal, faceCenter - solidCenter) < 0.0f) {
				normal = -normal;
			}

			const glm::vec4 col = f->selected ? faceColorActive : faceColor;

			SortedFace sf;
			glm::vec3 diff = faceCenter - camPos;
			sf.distSq = glm::dot(diff, diff);
			sf.tris.reserve((pts.size() - 2) * 3);

			// Triangulacja wachlarzowa (trojkaty, czworokaty, wielokaty wypukle)
			for (size_t i = 1; i + 1 < pts.size(); ++i) {
				sf.tris.push_back({ pts[0], normal, col });
				sf.tris.push_back({ pts[i], normal, col });
				sf.tris.push_back({ pts[i + 1], normal, col });
			}
			sortedFaces.push_back(std::move(sf));
		}

		if (sortedFaces.empty()) return;

		// Sortowanie od najdalszej sciany do najblizszej dla poprawnego polprzezroczystego blendingu
		std::sort(sortedFaces.begin(), sortedFaces.end(),
			[](const SortedFace& a, const SortedFace& b) {
				return a.distSq > b.distSq;
			});

		std::vector<FaceVertex> vertices;
		for (const auto& sf : sortedFaces) {
			vertices.insert(vertices.end(), sf.tris.begin(), sf.tris.end());
		}

		const v3d& ld = GS::Get().LightDirection;
		const glm::vec3 lightDir(ld.x, ld.y, ld.z);

		glDisable(GL_CULL_FACE);
		const bool isTransparent = (GS::Get().FaceColor.a < 255 || GS::Get().FaceColorActive.a < 255);
		glDepthMask(isTransparent ? GL_FALSE : GL_TRUE);

		glUseProgram(faceProgram);
		glUniformMatrix4fv(glGetUniformLocation(faceProgram, "uVP"), 1, GL_FALSE, glm::value_ptr(vp));
		glUniform3fv(glGetUniformLocation(faceProgram, "uLightDir"), 1, glm::value_ptr(lightDir));
		glUniform1f(glGetUniformLocation(faceProgram, "uAmbient"), GS::Get().AmbientLight);

		glBindVertexArray(faceVAO);
		glBindBuffer(GL_ARRAY_BUFFER, faceVBO);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(FaceVertex)), vertices.data(), GL_DYNAMIC_DRAW);
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

		glDepthMask(GL_TRUE);
		glBindVertexArray(0);
	}

	void drawEdges(const Solid* solid, const glm::mat4& view, const glm::mat4& vp, const glm::vec2& viewport) {
		std::vector<EdgeQuadVertex> quads;
		quads.reserve(solid->edges.size() * 6);

		const float zNear = -GS::Get().CameraNearPlane - 0.001f;
		const glm::vec4 edgeColor = toGlmColor(GS::Get().EdgeColor);
		const glm::vec4 edgeColorActive = toGlmColor(GS::Get().EdgeColorActive);

		for (const Edge* e : solid->edges) {
			if (!e || !e->p1 || !e->p2) continue;

			glm::vec3 pA = toGlmPos(e->p1);
			glm::vec3 pB = toGlmPos(e->p2);

			// Przyciecie odcinka do plaszczyzny near-plane w przestrzeni widoku
			const float zA = (view * glm::vec4(pA, 1.0f)).z;
			const float zB = (view * glm::vec4(pB, 1.0f)).z;
			if (zA > zNear && zB > zNear) continue;
			if (zA > zNear) {
				float t = (zNear - zA) / (zB - zA);
				pA = glm::mix(pA, pB, t);
			}
			else if (zB > zNear) {
				float t = (zNear - zB) / (zA - zB);
				pB = glm::mix(pB, pA, t);
			}

			const glm::vec4 col = e->selected ? edgeColorActive : edgeColor;

			// 2 trojkaty tworzace gruby odcinek
			quads.push_back({ pA, pB, glm::vec2(0.0f, -1.0f), col });
			quads.push_back({ pA, pB, glm::vec2(1.0f, -1.0f), col });
			quads.push_back({ pA, pB, glm::vec2(1.0f,  1.0f), col });

			quads.push_back({ pA, pB, glm::vec2(0.0f, -1.0f), col });
			quads.push_back({ pA, pB, glm::vec2(1.0f,  1.0f), col });
			quads.push_back({ pA, pB, glm::vec2(0.0f,  1.0f), col });
		}

		if (quads.empty()) return;

		glDisable(GL_CULL_FACE);
		glDepthMask(GL_TRUE);

		glUseProgram(edgeProgram);
		glUniformMatrix4fv(glGetUniformLocation(edgeProgram, "uVP"), 1, GL_FALSE, glm::value_ptr(vp));
		glUniform2fv(glGetUniformLocation(edgeProgram, "uViewport"), 1, glm::value_ptr(viewport));
		glUniform1f(glGetUniformLocation(edgeProgram, "uThickness"), GS::Get().EdgeThickness);

		glBindVertexArray(edgeVAO);
		glBindBuffer(GL_ARRAY_BUFFER, edgeVBO);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(quads.size() * sizeof(EdgeQuadVertex)), quads.data(), GL_DYNAMIC_DRAW);
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(quads.size()));
		glBindVertexArray(0);
	}

	void drawVertices(const Solid* solid, const glm::mat4& view, const glm::mat4& vp, const Camera& cam) {
		const float zNear = -GS::Get().CameraNearPlane;

		struct SortedPoint {
			float distSq;
			glm::vec3 pos;
			bool selected;
		};
		std::vector<SortedPoint> pts;
		pts.reserve(solid->vertices.size());

		for (const Vertex* v : solid->vertices) {
			if (!v) continue;
			glm::vec3 p = toGlmPos(v);
			if ((view * glm::vec4(p, 1.0f)).z > zNear) continue;

			glm::vec3 d = p - cam.position;
			pts.push_back({ glm::dot(d, d), p, v->selected });
		}

		if (pts.empty()) return;

		std::sort(pts.begin(), pts.end(),
			[](const SortedPoint& a, const SortedPoint& b) {
				return a.distSq > b.distSq;
			});

		const glm::vec4 vertexColor = toGlmColor(GS::Get().VertexColor);
		const glm::vec4 vertexColorActive = toGlmColor(GS::Get().VertexColorActive);

		std::vector<PointQuadVertex> quads;
		quads.reserve(pts.size() * 6);
		for (const auto& sp : pts) {
			const glm::vec4 col = sp.selected ? vertexColorActive : vertexColor;
			quads.push_back({ sp.pos, glm::vec2(-1.0f, -1.0f), col });
			quads.push_back({ sp.pos, glm::vec2( 1.0f, -1.0f), col });
			quads.push_back({ sp.pos, glm::vec2( 1.0f,  1.0f), col });

			quads.push_back({ sp.pos, glm::vec2(-1.0f, -1.0f), col });
			quads.push_back({ sp.pos, glm::vec2( 1.0f,  1.0f), col });
			quads.push_back({ sp.pos, glm::vec2(-1.0f,  1.0f), col });
		}

		const glm::vec3 camRight = cam.getRight();
		const glm::vec3 camUp = cam.getUp();

		glDisable(GL_CULL_FACE);
		glDepthMask(GL_TRUE);

		glUseProgram(vertexProgram);
		glUniformMatrix4fv(glGetUniformLocation(vertexProgram, "uVP"), 1, GL_FALSE, glm::value_ptr(vp));
		glUniform3fv(glGetUniformLocation(vertexProgram, "uCamRight"), 1, glm::value_ptr(camRight));
		glUniform3fv(glGetUniformLocation(vertexProgram, "uCamUp"), 1, glm::value_ptr(camUp));
		glUniform1f(glGetUniformLocation(vertexProgram, "uRadius"), GS::Get().VertexRadius);

		glBindVertexArray(vertexVAO);
		glBindBuffer(GL_ARRAY_BUFFER, vertexVBO);
		glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(quads.size() * sizeof(PointQuadVertex)), quads.data(), GL_DYNAMIC_DRAW);
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(quads.size()));
		glBindVertexArray(0);
	}
};
