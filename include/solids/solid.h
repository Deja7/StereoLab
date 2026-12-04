#pragma once
#include <vector>
#include <unordered_map>
#include "utility/var3d.h"
class Unit {

};

class Vertex : public Unit, public Var3 {
public:
	using Var3::Var3;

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
	std::vector<Vertex*>p2;
};

class Solid {
	std::vector<Vertex*>vertices;
	std::vector<Edge*>edges;
	std::vector<Face*>faces;
	Solid(){}
};