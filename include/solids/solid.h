#pragma once
#include <vector>
#include <string>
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
	ClickZoneVertex czv;
	Vertex(float ix, float iy, float iz, int id, std::string name) : id(id), name(name) {
		x = ix;
		y = iy;
		z = iz;

		czv.X = &x;
		czv.Y = &y;
		czv.Z = &z;
		czv.r = 25;
		czv.target = this;

		CM::Get().RegisterZone(&czv);
	}
	void OnClick() {
		std::cout << "Clicked on vertex " << name << ", id=" << id << "\n";
		std::cout << x.val() << " " << y.val() << " " << z.val() << "\n";
	}
};

class Edge : public Unit {
public:
	Vertex* p1;
	Vertex* p2;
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
	}

	void genPyramid() {
		vertices.resize(5);
		edges.resize(8);
		for (int i = 0; i < 8; i++) edges[i] = new Edge();
		faces.resize(5);
		for (int i = 0; i < 5; i++) faces[i] = new Face();

		vertices[0] = new Vertex(-1, 0, -1, 0, "A");
		vertices[1] = new Vertex(1, 0, -1, 1, "B");
		vertices[2] = new Vertex(1, 0, 1, 2, "C");
		vertices[3] = new Vertex(-1, 0, 1, 3, "D");
		vertices[4] = new Vertex(0, 2, 0, 4, "S");

		edges[0]->p1 = vertices[0];
		edges[0]->p2 = vertices[1];
		edges[1]->p1 = vertices[1];
		edges[1]->p2 = vertices[2];
		edges[2]->p1 = vertices[2];
		edges[2]->p2 = vertices[3];
		edges[3]->p1 = vertices[3];
		edges[3]->p2 = vertices[0];
		edges[4]->p1 = vertices[0];
		edges[4]->p2 = vertices[4];
		edges[5]->p1 = vertices[1];
		edges[5]->p2 = vertices[4];
		edges[6]->p1 = vertices[2];
		edges[6]->p2 = vertices[4];
		edges[7]->p1 = vertices[3];
		edges[7]->p2 = vertices[4];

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