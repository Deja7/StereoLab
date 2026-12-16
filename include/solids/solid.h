#pragma once
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <unordered_map>
#include <iostream>
#include "utility/var3d.h"
#include "render/renderqueue.h"
#include "control/ClickManager.h"
class Unit {

};

class Vertex : public Unit, public Var3, public Clickable {
public:
	using Var3::Var3;
	int id = -1;
	std::string name = "";
	bool selected = false;
	ClickZoneVertex czv;
	void setZone() {
		czv.X = &x;
		czv.Y = &y;
		czv.Z = &z;
		czv.target = this;
		CM::Get().RegisterZone(&czv);
	}
	~Vertex() override {
		CM::Get().RemoveZone(&czv);
	}
	Vertex(float ix, float iy, float iz, int id, std::string name) : id(id), name(name) {
		x = ix;
		y = iy;
		z = iz;
		setZone();
	}
	Vertex(Var ix, Var iy, Var iz, int id, std::string name) : id(id), name(name) {
		x = ix;
		y = iy;
		z = iz;
		setZone();
	}
	void OnClick() override {
		std::cout << "Clicked on vertex " << name << ", id=" << id << "\n";
		std::cout << x.val() << " " << y.val() << " " << z.val() << "\n";
		selected = !selected;
	}
	void UnClick() override {
		selected = false;
	}
};

class Edge : public Unit, public Clickable {
public:
	Vertex* p1 = nullptr;
	Vertex* p2 = nullptr;

	bool selected = false;
	ClickZoneEdge cze;

	Edge() = default;
	Edge(Vertex* v1, Vertex* v2) : p1(v1), p2(v2) {
		setZone();
	}
	~Edge() override {
		CM::Get().RemoveZone(&cze);
	}

	void setZone() {
		cze.p1 = p1;
		cze.p2 = p2;
		cze.target = this;
		CM::Get().RegisterZone(&cze);
	}

	std::string name() const {
		if (!p1 || !p2) return "";
		return (p1->name <= p2->name) ? (p1->name + p2->name) : (p2->name + p1->name);
	}

	void OnClick() override {
		selected = !selected;
		if (p1 && p2) {
			std::cout << "Clicked on edge |" << name() << "| " << length().val() << "\n";
		}
	}

	void UnClick() override {
		selected = false;
	}

	Var length() {
		Var l = 0;
		Var dx = p1->x - p2->x;
		Var dy = p1->y - p2->y;
		Var dz = p1->z - p2->z;
		l = dx * dx + dy * dy + dz * dz;
		l = l.sqrt();
		return l;
	}
};

class Face : public Unit {
public:
	bool selected = false;
	std::vector<Vertex*>v;
};

class Solid {
public:
	std::vector<Vertex*>vertices;
	std::vector<Edge*>edges;
	std::vector<Face*>faces;
	Solid(){}
	void draw() {
		RenderSolid* rt = new RenderSolid;
		rt->solid = this;
		RQ::Get().queue.push((RenderTask*)rt);

		for (Vertex* v : vertices) {
			if (!v || !v->selected) continue;
			float sx = 0.0f, sy = 0.0f;
			if (!Camera::Get().worldToScreen(
				static_cast<float>(v->x.val()),
				static_cast<float>(v->y.val()),
				static_cast<float>(v->z.val()),
				sx, sy)) continue;

			RenderTooltip* tt = new RenderTooltip;
			const std::string label = v->name.empty() ? ("V" + std::to_string(v->id)) : v->name;
			tt->parts.push_back(TooltipPart::Text(label + " ("));
			tt->parts.push_back(TooltipPart::Math(v->x.Value));
			tt->parts.push_back(TooltipPart::Text(", "));
			tt->parts.push_back(TooltipPart::Math(v->y.Value));
			tt->parts.push_back(TooltipPart::Text(", "));
			tt->parts.push_back(TooltipPart::Math(v->z.Value));
			tt->parts.push_back(TooltipPart::Text(")"));
			tt->x = sx;
			tt->y = sy+25;
			RQ::Get().queue.push((RenderTask*)tt);
		}

		for (Edge* e : edges) {
			if (!e || !e->selected || !e->p1 || !e->p2) continue;
			float mx = static_cast<float>(e->p1->x.val() + e->p2->x.val()) * 0.5f;
			float my = static_cast<float>(e->p1->y.val() + e->p2->y.val()) * 0.5f;
			float mz = static_cast<float>(e->p1->z.val() + e->p2->z.val()) * 0.5f;
			float sx = 0.0f, sy = 0.0f;
			if (!Camera::Get().worldToScreen(mx, my, mz, sx, sy)) continue;

			RenderTooltip* tt = new RenderTooltip;
			std::ostringstream oss;
			oss << "|" << e->name() << "| = " << std::setprecision(4) << e->length().val();
			tt->text = oss.str();
			tt->x = sx;
			tt->y = sy;
			tt->centerY = true;
			RQ::Get().queue.push((RenderTask*)tt);
		}

		for (Face* f : faces) {
			if (!f || !f->selected) continue;
			std::string names;
			float cx = 0.0f, cy = 0.0f, cz = 0.0f;
			int cnt = 0;
			for (Vertex* v : f->v) {
				if (!v) continue;
				names += v->name;
				cx += static_cast<float>(v->x.val());
				cy += static_cast<float>(v->y.val());
				cz += static_cast<float>(v->z.val());
				cnt++;
			}
			if (cnt == 0) continue;
			float sx = 0.0f, sy = 0.0f;
			if (!Camera::Get().worldToScreen(cx / cnt, cy / cnt, cz / cnt, sx, sy)) continue;

			RenderTooltip* tt = new RenderTooltip;
			tt->text = names.empty() ? "Face" : ("Face " + names);
			tt->x = sx;
			tt->y = sy;
			RQ::Get().queue.push((RenderTask*)tt);
		}
	}

	void genPyramid() {
		vertices.resize(5);
		edges.resize(8);
		faces.resize(5);
		for (int i = 0; i < 5; i++) faces[i] = new Face();

		vertices[0] = new Vertex(Var("-PI/3"), Var("ROOT(2,6)"), Var("-1"), 0, "A");
		//vertices[0] = new Vertex(-1, 0, -1, 0, "A");
		vertices[1] = new Vertex(1, 0, -1, 1, "B");
		vertices[2] = new Vertex(1, 0, 1, 2, "C");
		vertices[3] = new Vertex(-1, 0, 1, 3, "D");
		vertices[4] = new Vertex(0, 2, 0, 4, "S");

		edges[0] = new Edge(vertices[0], vertices[1]);
		edges[1] = new Edge(vertices[1], vertices[2]);
		edges[2] = new Edge(vertices[2], vertices[3]);
		edges[3] = new Edge(vertices[3], vertices[0]);
		edges[4] = new Edge(vertices[0], vertices[4]);
		edges[5] = new Edge(vertices[1], vertices[4]);
		edges[6] = new Edge(vertices[2], vertices[4]);
		edges[7] = new Edge(vertices[3], vertices[4]);

		faces[0]->v.resize(4);
		faces[1]->v.resize(3);
		faces[2]->v.resize(3);
		faces[3]->v.resize(3);
		faces[4]->v.resize(3);

		faces[0]->v[0] = vertices[0];
		faces[0]->v[1] = vertices[1];
		faces[0]->v[2] = vertices[2];
		faces[0]->v[3] = vertices[3];

		faces[1]->v[0] = vertices[0];
		faces[1]->v[1] = vertices[1];
		faces[1]->v[2] = vertices[4];

		faces[2]->v[0] = vertices[1];
		faces[2]->v[1] = vertices[2];
		faces[2]->v[2] = vertices[4];

		faces[3]->v[0] = vertices[2];
		faces[3]->v[1] = vertices[3];
		faces[3]->v[2] = vertices[4];

		faces[4]->v[0] = vertices[3];
		faces[4]->v[1] = vertices[0];
		faces[4]->v[2] = vertices[4];

	}


	
};