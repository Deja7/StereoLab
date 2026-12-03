#pragma once
#include <iostream>
#include <vector>
#define pb push_back
#include <math.h>
#include <string>
#include <stack>
#include <set>
#include <unordered_map>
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

		std::string strValue() {
			return "[ " + Numerator->strValue() + " | " +
				Denominator->strValue() + " ] ";
		}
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
			else if (input.substr(i, 3) == "POW") { out.pb("POWER"); i += 2; }
			else if (input.substr(i, 5) == "POWER") { out.pb("POWER"); i += 4; }
			else if (input.substr(i, 4) == "ROOT") { out.pb("ROOT"); i += 3; }
			else if (input.substr(i, 2) == "PI") { out.pb("PI"); i += 1; }

			//numbers
			else if (input[i] >= '0' && input[i] <= '9') {
				std::string buff = "";
				while (i < input.size() && (input[i] >= '0' && input[i] <= '9' || input[i] == '.')) {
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
		if (1) {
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

	bool isConst(const std::string& tmp) {
		return !(tmp == "+" || tmp == "-" || tmp == "*" || tmp == "/" ||
			tmp == "POWER" || tmp == "ROOT" || tmp == "(" || tmp == ")");
	}

	bool isOperator(const std::string& tmp) {
		return tmp == "+" || tmp == "-" || tmp == "*" || tmp == "/" ||
			tmp == "POWER" || tmp == "ROOT";
	}

	void shuntingYard(std::vector<std::string>& tokens) {
		std::stack<std::string>ops;
		std::vector<std::string>out;

		std::unordered_map<std::string, int>prec;
		prec["+"] = 2;
		prec["-"] = 2;
		prec["*"] = 3;
		prec["/"] = 3;
		prec["POWER"] = 4;
		prec["ROOT"] = 4;

		int i = 0;
		while (i < tokens.size()) {
			std::string token = tokens[i];

			if (isOperator(token)) {
				if (ops.empty()) ops.push(token);
				else {
					while (!ops.empty() && prec[token] <= prec[ops.top()]) {
						out.pb(ops.top());
						ops.pop();
					}
					ops.push(token);
				}
			}
			else if (isConst(token)) {
				out.pb(token);
			}
			else if (token == "(") {
				ops.push(token);
			}
			else if (token == ")") {
				while (ops.top() != "(") {
					out.pb(ops.top());
					ops.pop();
				}
				ops.pop();
			}
			i++;
		}

		while (!ops.empty()) {
			out.pb(ops.top());
			ops.pop();
		}

		tokens = out;

		if (1) {
			for (const std::string s : tokens) {
				std::cout << s << " | ";
			}
			std::cout << "\n";
		}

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
		shuntingYard(tokens);

		//5 transform tokens to NP structure

		return 1;
	}


};