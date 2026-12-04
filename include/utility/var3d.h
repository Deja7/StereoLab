#pragma once
#include "utility/num.h"

class Var3 {
public:
	Var x;
	Var y;
	Var z;

	Var3() {}

	Var3(Var x, Var y, Var z) :x(x), y(y), z(z) {}
	Var3(float x, float y, float z) : x(x), y(y), z(z) {}
	Var3(double x, double y, double z) :x(x), y(y), z(z) {}
	Var3(int x, int y, int z) :x(x), y(y), z(z) {}
	Var3(ll x, ll y, ll z) :x(x), y(y), z(z) {}

	Var3(Var a) : x(a), y(a), z(a) {}
	Var3(float a) : x(a), y(a), z(a) {}
	Var3(double a) : x(a), y(a), z(a) {}
	Var3(int a) : x(a), y(a), z(a) {}
	Var3(ll a) : x(a), y(a), z(a) {}
};