#pragma once
#include <iostream>
#include <vector>
#include <math.h>
#include <string>
#define ll long long

//number Primitives
namespace NP {

	class Primitive {
	public:
		std::string strValue() { return ""; }
	};

	class Whole : public Primitive {
	public:
		ll Value;
		Whole() : Value(0) {}
		Whole(int value) : Value((ll)value) {}

		std::string strValue() { return std::to_string(Value); }
	};

	class Decimal : public Primitive {
	public:
		double Value;
		Decimal() : Value(0.0) {}
		Decimal(double value) : Value(value) {}

		std::string strValue() { return std::to_string(Value); }
	};

	class Fraction : public Primitive {
	public:
		Primitive* Numerator;
		Primitive* Denominator;

		std::string strValue() { return "[ " + Numerator->strValue() + " | " +
			Denominator->strValue() + " ] "; }
	};

	class Sum : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " + " + Right->strValue() + " "; }
	};

	class Diffrence : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " - " + Right->strValue() + " "; }
	};

	class Multiplication : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " * " + Right->strValue() + " "; }
	};

	class Division : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " / " + Right->strValue() + " "; }
	};

	class Parenthesis : public Primitive {
	public:
		Primitive* Value;

		std::string strValue() { return "(" + Value->strValue() + ") "; }
	};

	class Root : public Primitive {
	public:
		Primitive* Power;
		Primitive* Value;
		std::string strValue() { return "ROOT(" + Value->strValue() + ", " + Power->strValue() + ") "; }
	};

	class PI : public Primitive {
	public:
		std::string strValue() { return "PI "; }
	};

}

class Var {
public:
	NP::Primitive* Value;
	Var() { Value = nullptr; }
	Var(int a) { Value = (NP::Primitive*)(new NP::Whole(a)); }
	Var(long long a) { Value = (NP::Primitive*)(new NP::Whole(a)); }

	Var(float a) { Value = (NP::Primitive*)(new NP::Decimal(a)); }
	Var(double a) { Value = (NP::Primitive*)(new NP::Decimal(a)); }

	void printStr() {
		std::cout << Value->strValue();
	}


};