#pragma once
#include <iostream>
#include <vector>
#define pb push_back
#include <math.h>
#include <string>
#include <stack>
#include <set>
#define ll long long
#define chars "+-*/()[].,"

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

	class Addition : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " + " + Right->strValue() + " "; }
	};

	class Subtraction : public Primitive {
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
		Primitive* Nth;
		Primitive* Value;
		std::string strValue() { return "ROOT(" + Value->strValue() + ", " + Nth->strValue() + ") "; }
	};

	class Power : public Primitive {
	public:
		Primitive* Nth;
		Primitive* Value;
		std::string strValue() { return "POW(" + Value->strValue() + ", " + Nth->strValue() + ") "; }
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

	void sanitizeText(std::string& input) {
		std::string buff = "";
		//cleanup
		for (int i = 0; i < input.size(); i++) {
			if (input[i] >= 'a' && input[i] < 'z') buff += (input[i] + ('A' - 'a'));
			else if (input[i] >= 'A' && input[i] <= 'Z') buff += input[i];
			else if (input[i] >= '0' && input[i] <= '9') buff += input[i];
			//else if (input[i] == ',') buff += ".";
			else if (((std::string)chars).find(input[i]) != std::string::npos) buff += input[i];
		}
		input = buff;

		if (0) {
			std::cout << buff << "\n";
		}
	}

	void tokenizeText(std::string& input, std::vector<std::string>& out) {
		for (int i = 0; i < input.size(); i++) {
			//operators
			if (((std::string)chars).find(input[i]) != std::string::npos) {
				out.pb(input.substr(i, 1));
			}

			//keywords POWER (or POW), ROOT, PI
			else if (input.substr(i, 3) == "POW") { out.pb("POWER"); i += 3; }
			else if (input.substr(i, 5) == "POWER") { out.pb("POWER"); i += 5; }
			else if (input.substr(i, 4) == "ROOT") { out.pb("ROOT"); i += 4; }
			else if (input.substr(i, 2) == "PI") { out.pb("PI"); i += 2; }

			//numbers
			else if (input[i] >= '0' && input[i] <= '9') {
				std::string buff = "";
				while (i < input.size() && (input[i] >= '0' && input[i] <= '9' || input[i] == '.') ){
					buff += input[i];
					i++;
				}
				i--;
				out.pb(buff);
			}
			else {
				out.pb(input.substr(i, 1));
			}
		}

		//show tokens after tokenization
		if (true) {
			for (const std::string s : out) {
				std::cout << s << " | ";
			}
			std::cout << "\n";
		}
	}



	bool validateText(std::string input) {
		//TODO - return 1 if input is correct, "(1+2)*3-root(5, 2)"
		//return 0 if incorrect, "*(1-)power(67)"
		return 1;
	}
	bool genFromText(std::string input) {
		//1 sanitize
		sanitizeText(input);

		//2 tokenize
		std::vector<std::string>tokens;
		tokenizeText(input, tokens);

		//3 validate
		if (!validateText(input)) return 0;

		//4 shunting yard algorithm
		
		//5 transform tokens to NP structure
		
		return 1;
	}


};