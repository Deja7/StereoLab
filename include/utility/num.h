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
		virtual std::string strValue() { return ""; }
		virtual double dbValue() { return 0; }
	};

	class Whole : public Primitive {
	public:
		ll Value;
		Whole() : Value(0) {}
		Whole(ll value) : Value((ll)value) {}
		Whole(int value) : Value((ll)value) {}

		std::string strValue() { return std::to_string(Value); }
		double dbValue() { return (double)Value; }
	};

	class Decimal : public Primitive {
	public:
		double Value;
		Decimal() : Value(0.0) {}
		Decimal(double value) : Value(value) {}
		Decimal(float value) : Value(value) {}

		std::string strValue() { return std::to_string(Value); }
		double dbValue() { return Value; }
	};

	class Fraction : public Primitive {
	public:
		Primitive* Numerator;
		Primitive* Denominator;

		std::string strValue() {
			return "[ " + Numerator->strValue() + " | " +
				Denominator->strValue() + " ] ";
		}

		double dbValue() { return Numerator->dbValue() / Denominator->dbValue(); }
	};

	class Addition : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " + " + Right->strValue() + " "; }
		double dbValue() { return Left->dbValue() + Right->dbValue(); }
	};

	class Subtraction : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " - " + Right->strValue() + " "; }
		double dbValue() { return Left->dbValue() - Right->dbValue(); }
	};

	class Multiplication : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " * " + Right->strValue() + " "; }
		double dbValue() { return Left->dbValue() * Right->dbValue(); }
	};

	class Division : public Primitive {
	public:
		Primitive* Left;
		Primitive* Right;

		std::string strValue() { return Left->strValue() + " / " + Right->strValue() + " "; }
		double dbValue() { return Left->dbValue() / Right->dbValue(); }
	};

	class Parenthesis : public Primitive {
	public:
		Primitive* Value;

		std::string strValue() { return "(" + Value->strValue() + ") "; }
		double dbValue() { return Value->dbValue(); }
	};

	class Root : public Primitive {
	public:
		Primitive* Nth;
		Primitive* Value;
		std::string strValue() { return "ROOT(" + Value->strValue() + ", " + Nth->strValue() + ") "; }
		double dbValue() { return pow(Value->dbValue(), 1.0 / Nth->dbValue()); }
	};

	class Power : public Primitive {
	public:
		Primitive* Nth;
		Primitive* Value;
		std::string strValue() { return "POW(" + Value->strValue() + ", " + Nth->strValue() + ") "; }
		double dbValue() { return pow(Value->dbValue(), Nth->dbValue()); }
	};

	class PI : public Primitive {
	public:
		std::string strValue() { return "PI "; }
		double dbValue() { return 3.141592653589793; }
	};

}

class Var {
private:
	void sanitizeText(std::string& input) {
		std::string buff = "";
		//cleanup
		for (int i = 0; i < input.size(); i++) {
			if (input[i] >= 'a' && input[i] <= 'z') buff += (input[i] + ('A' - 'a'));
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
			//numbers
			if (input[i] >= '0' && input[i] <= '9') {
				std::string buff = "";
				while (i < input.size() && (input[i] >= '0' && input[i] <= '9' || input[i] == '.')) {
					buff += input[i];
					i++;
				}
				i--;
				out.pb(buff);
			}

			//operators
			else if (((std::string)chars).find(input[i]) != std::string::npos) {
				out.pb(input.substr(i, 1));
			}

			//keywords POWER (or POW), ROOT, PI
			else if (input.substr(i, 5) == "POWER") { out.pb("POWER"); i += 4; }
			else if (input.substr(i, 3) == "POW") { out.pb("POWER"); i += 2; }
			else if (input.substr(i, 4) == "ROOT") { out.pb("ROOT"); i += 3; }
			else if (input.substr(i, 2) == "PI") { out.pb("PI"); i += 1; }
			else {
				out.pb(input.substr(i, 1));
			}
		}

		//show tokens after tokenization
		if (0) {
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

	bool isValidWhole(const std::string& tok) const {
		if (tok.empty()) return false;
		for (char c : tok) {
			if (c < '0' || c > '9') return false;
		}
		return true;
	}

	bool isValidDecimal(const std::string& tok) const {
		if (tok.empty()) return false;
		size_t dotPos = tok.find('.');
		if (dotPos == std::string::npos || dotPos == 0 || dotPos == tok.size() - 1) return false;
		if (tok.find('.', dotPos + 1) != std::string::npos) return false;
		for (size_t i = 0; i < tok.size(); i++) {
			if (i == dotPos) continue;
			if (tok[i] < '0' || tok[i] > '9') return false;
		}
		return true;
	}

	bool expectToken(const std::vector<std::string>& tokens, size_t& pos, const std::string& expected, bool& ok) const {
		if (pos >= tokens.size() || tokens[pos] != expected) {
			ok = false;
			return false;
		}
		pos++;
		return true;
	}

	// expr -> term ( ('+' | '-') term )*
	NP::Primitive* rdParseExpr(const std::vector<std::string>& tokens, size_t& pos, bool& ok) {
		NP::Primitive* left = rdParseTerm(tokens, pos, ok);
		if (!ok) return nullptr;

		while (pos < tokens.size() && (tokens[pos] == "+" || tokens[pos] == "-")) {
			std::string op = tokens[pos++];
			NP::Primitive* right = rdParseTerm(tokens, pos, ok);
			if (!ok) return nullptr;

			if (op == "+") {
				auto* node = new NP::Addition();
				node->Left = left;
				node->Right = right;
				left = node;
			}
			else {
				auto* node = new NP::Subtraction();
				node->Left = left;
				node->Right = right;
				left = node;
			}
		}
		return left;
	}

	// term -> unary ( ('*' | '/') unary )*
	NP::Primitive* rdParseTerm(const std::vector<std::string>& tokens, size_t& pos, bool& ok) {
		NP::Primitive* left = rdParseUnary(tokens, pos, ok);
		if (!ok) return nullptr;

		while (pos < tokens.size() && (tokens[pos] == "*" || tokens[pos] == "/")) {
			std::string op = tokens[pos++];
			NP::Primitive* right = rdParseUnary(tokens, pos, ok);
			if (!ok) return nullptr;

			if (op == "*") {
				auto* node = new NP::Multiplication();
				node->Left = left;
				node->Right = right;
				left = node;
			}
			else {
				auto* node = new NP::Division();
				node->Left = left;
				node->Right = right;
				left = node;
			}
		}
		return left;
	}

	// unary -> ('+' | '-') unary | primary
	NP::Primitive* rdParseUnary(const std::vector<std::string>& tokens, size_t& pos, bool& ok) {
		if (pos < tokens.size() && tokens[pos] == "+") {
			pos++;
			return rdParseUnary(tokens, pos, ok);
		}
		if (pos < tokens.size() && tokens[pos] == "-") {
			pos++;
			NP::Primitive* operand = rdParseUnary(tokens, pos, ok);
			if (!ok) return nullptr;

			auto* sub = new NP::Subtraction();
			sub->Left = new NP::Whole(0);
			sub->Right = operand;

			auto* par = new NP::Parenthesis();
			par->Value = sub;
			return par;
		}
		return rdParsePrimary(tokens, pos, ok);
	}

	// primary -> '(' expr ')' | 'ROOT' '(' expr ',' expr ')' | 'POWER' '(' expr ',' expr ')' | 'PI' | number
	NP::Primitive* rdParsePrimary(const std::vector<std::string>& tokens, size_t& pos, bool& ok) {
		if (pos >= tokens.size()) {
			ok = false;
			return nullptr;
		}

		const std::string& tok = tokens[pos];

		if (tok == "(") {
			pos++;
			NP::Primitive* inner = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ")", ok)) return nullptr;

			auto* node = new NP::Parenthesis();
			node->Value = inner;
			return node;
		}

		if (tok == "ROOT") {
			pos++;
			if (!expectToken(tokens, pos, "(", ok)) return nullptr;
			NP::Primitive* val = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ",", ok)) return nullptr;
			NP::Primitive* nth = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ")", ok)) return nullptr;

			auto* node = new NP::Root();
			node->Value = val;
			node->Nth = nth;
			return node;
		}

		if (tok == "POWER") {
			pos++;
			if (!expectToken(tokens, pos, "(", ok)) return nullptr;
			NP::Primitive* val = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ",", ok)) return nullptr;
			NP::Primitive* nth = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ")", ok)) return nullptr;

			auto* node = new NP::Power();
			node->Value = val;
			node->Nth = nth;
			return node;
		}

		if (tok == "PI") {
			pos++;
			return new NP::PI();
		}

		if (isValidWhole(tok)) {
			pos++;
			try {
				return new NP::Whole(std::stoll(tok));
			}
			catch (...) {
				try {
					return new NP::Decimal(std::stod(tok));
				}
				catch (...) {
					ok = false;
					return nullptr;
				}
			}
		}

		if (isValidDecimal(tok)) {
			pos++;
			try {
				return new NP::Decimal(std::stod(tok));
			}
			catch (...) {
				ok = false;
				return nullptr;
			}
		}

		ok = false;
		return nullptr;
	}

	bool recursiveDescent(const std::vector<std::string>& tokens) {
		if (tokens.empty()) {
			Value = nullptr;
			return false;
		}

		size_t pos = 0;
		bool ok = true;
		NP::Primitive* root = rdParseExpr(tokens, pos, ok);

		if (!ok || pos != tokens.size() || root == nullptr) {
			Value = nullptr;
			return false;
		}

		Value = root;
		return true;
	}

	public:
	NP::Primitive* Value;
	Var() { Value = nullptr; }
	Var(int a) { Value = (NP::Primitive*)(new NP::Whole(a)); }
	Var(long long a) { Value = (NP::Primitive*)(new NP::Whole(a)); }

	Var(float a) { Value = (NP::Primitive*)(new NP::Decimal(a)); }
	Var(double a) { Value = (NP::Primitive*)(new NP::Decimal(a)); }

	Var(NP::Primitive* np) { Value = np; }

	void printStr() {
		std::cout << Value->strValue();
	}

	bool genFromText(std::string input) {
		//1 sanitize
		sanitizeText(input);

		//2 tokenize
		std::vector<std::string>tokens;
		tokenizeText(input, tokens);

		//3 validate
		if (!validateText(input)) return 0;

		//4 transform tokens to NP structure
		if (!recursiveDescent(tokens)) return 0;

		return 1;
	}

	double val() {
		return Value->dbValue();
	}

	Var operator+(const Var other) {
		NP::Addition* tmp = new NP::Addition;
		tmp->Left = this->Value;
		tmp->Right = other.Value;
		Var out(tmp);
		return out;
	}

	Var operator-(const Var other) {
		NP::Subtraction* tmp = new NP::Subtraction;
		tmp->Left = this->Value;
		tmp->Right = other.Value;
		Var out(tmp);
		return out;
	}

	Var operator*(const Var other) {
		NP::Multiplication* tmp = new NP::Multiplication;
		tmp->Left = this->Value;
		tmp->Right = other.Value;
		Var out(tmp);
		return out;
	}

	Var operator/(const Var other) {
		NP::Division* tmp = new NP::Division;
		tmp->Left = this->Value;
		tmp->Right = other.Value;
		Var out(tmp);
		return out;
	}


	void operator=(double a) {
		Value = (NP::Primitive*)new NP::Decimal;
		((NP::Decimal*)Value)->Value = a;
	}

	void operator=(float a) {
		Value = (NP::Primitive*)new NP::Decimal;
		((NP::Decimal*)Value)->Value = a;
	}

	void operator=(ll a) {
		Value = (NP::Primitive*)new NP::Whole;
		((NP::Whole*)Value)->Value = a;
	}

	void operator=(int a) {
		Value = (NP::Primitive*)new NP::Whole;
		((NP::Whole*)Value)->Value = a;
	}

	void operator=(Var other) {
		Value = other.Value;
	}

	Var sqrt() {
		Var tmp;
		NP::Root* root = new NP::Root;
		NP::Whole* whole2 = new NP::Whole;
		whole2->Value = 2;
		root->Nth = whole2;
		root->Value = this->Value;
		tmp.Value = (NP::Primitive*)root;
		return tmp;
	}
};