#pragma once
#include <iostream>
#include <vector>
#define pb push_back
#include <math.h>
#include <string>
#include <stack>
#include <set>
#include <unordered_map>
#include <memory>
#include <cstddef>
#define ll long long
#define chars "+-*/()[].,"

//number Primitives
namespace NP {

	enum class NodeType {
		Primitive,
		Whole,
		Decimal,
		Fraction,
		Addition,
		Subtraction,
		Multiplication,
		Division,
		Parenthesis,
		Root,
		Power,
		PI
	};

	class Primitive {
	public:
		virtual ~Primitive() = default;
		virtual NodeType getType() const { return NodeType::Primitive; }
		virtual std::string strValue() const { return ""; }
		virtual double dbValue() const { return 0.0; }
	};

	using Ptr = std::shared_ptr<Primitive>;

	class Whole : public Primitive {
	public:
		ll Value = 0;
		Whole() = default;
		Whole(ll value) : Value(value) {}
		Whole(int value) : Value(static_cast<ll>(value)) {}

		NodeType getType() const override { return NodeType::Whole; }
		std::string strValue() const override { return std::to_string(Value); }
		double dbValue() const override { return static_cast<double>(Value); }
	};

	class Decimal : public Primitive {
	public:
		double Value = 0.0;
		Decimal() = default;
		Decimal(double value) : Value(value) {}
		Decimal(float value) : Value(static_cast<double>(value)) {}

		NodeType getType() const override { return NodeType::Decimal; }
		std::string strValue() const override { return std::to_string(Value); }
		double dbValue() const override { return Value; }
	};

	class Fraction : public Primitive {
	public:
		Ptr Numerator;
		Ptr Denominator;

		Fraction() = default;
		Fraction(Ptr numerator, Ptr denominator)
			: Numerator(std::move(numerator)), Denominator(std::move(denominator)) {}

		NodeType getType() const override { return NodeType::Fraction; }
		std::string strValue() const override {
			return "[ " + (Numerator ? Numerator->strValue() : "") + " | " +
				(Denominator ? Denominator->strValue() : "") + " ] ";
		}

		double dbValue() const override {
			if (!Numerator || !Denominator) return 0.0;
			return Numerator->dbValue() / Denominator->dbValue();
		}
	};

	class Addition : public Primitive {
	public:
		Ptr Left;
		Ptr Right;

		Addition() = default;
		Addition(Ptr left, Ptr right) : Left(std::move(left)), Right(std::move(right)) {}

		NodeType getType() const override { return NodeType::Addition; }
		std::string strValue() const override {
			return (Left ? Left->strValue() : "") + " + " + (Right ? Right->strValue() : "") + " ";
		}
		double dbValue() const override {
			return (Left ? Left->dbValue() : 0.0) + (Right ? Right->dbValue() : 0.0);
		}
	};

	class Subtraction : public Primitive {
	public:
		Ptr Left;
		Ptr Right;

		Subtraction() = default;
		Subtraction(Ptr left, Ptr right) : Left(std::move(left)), Right(std::move(right)) {}

		NodeType getType() const override { return NodeType::Subtraction; }
		std::string strValue() const override {
			return (Left ? Left->strValue() : "") + " - " + (Right ? Right->strValue() : "") + " ";
		}
		double dbValue() const override {
			return (Left ? Left->dbValue() : 0.0) - (Right ? Right->dbValue() : 0.0);
		}
	};

	class Multiplication : public Primitive {
	public:
		Ptr Left;
		Ptr Right;

		Multiplication() = default;
		Multiplication(Ptr left, Ptr right) : Left(std::move(left)), Right(std::move(right)) {}

		NodeType getType() const override { return NodeType::Multiplication; }
		std::string strValue() const override {
			return (Left ? Left->strValue() : "") + " * " + (Right ? Right->strValue() : "") + " ";
		}
		double dbValue() const override {
			return (Left ? Left->dbValue() : 0.0) * (Right ? Right->dbValue() : 0.0);
		}
	};

	class Division : public Primitive {
	public:
		Ptr Left;
		Ptr Right;

		Division() = default;
		Division(Ptr left, Ptr right) : Left(std::move(left)), Right(std::move(right)) {}

		NodeType getType() const override { return NodeType::Division; }
		std::string strValue() const override {
			return (Left ? Left->strValue() : "") + " / " + (Right ? Right->strValue() : "") + " ";
		}
		double dbValue() const override {
			if (!Left || !Right) return 0.0;
			return Left->dbValue() / Right->dbValue();
		}
	};

	class Parenthesis : public Primitive {
	public:
		Ptr Value;

		Parenthesis() = default;
		explicit Parenthesis(Ptr value) : Value(std::move(value)) {}

		NodeType getType() const override { return NodeType::Parenthesis; }
		std::string strValue() const override {
			return "(" + (Value ? Value->strValue() : "") + ") ";
		}
		double dbValue() const override {
			return Value ? Value->dbValue() : 0.0;
		}
	};

	class Root : public Primitive {
	public:
		Ptr Nth;
		Ptr Value;

		Root() = default;
		Root(Ptr value, Ptr nth) : Nth(std::move(nth)), Value(std::move(value)) {}

		NodeType getType() const override { return NodeType::Root; }
		std::string strValue() const override {
			return "ROOT(" + (Value ? Value->strValue() : "") + ", " + (Nth ? Nth->strValue() : "") + ") ";
		}
		double dbValue() const override {
			if (!Value || !Nth) return 0.0;
			return pow(Value->dbValue(), 1.0 / Nth->dbValue());
		}
	};

	class Power : public Primitive {
	public:
		Ptr Nth;
		Ptr Value;

		Power() = default;
		Power(Ptr value, Ptr nth) : Nth(std::move(nth)), Value(std::move(value)) {}

		NodeType getType() const override { return NodeType::Power; }
		std::string strValue() const override {
			return "POW(" + (Value ? Value->strValue() : "") + ", " + (Nth ? Nth->strValue() : "") + ") ";
		}
		double dbValue() const override {
			if (!Value || !Nth) return 0.0;
			return pow(Value->dbValue(), Nth->dbValue());
		}
	};

	class PI : public Primitive {
	public:
		NodeType getType() const override { return NodeType::PI; }
		std::string strValue() const override { return "PI "; }
		double dbValue() const override { return 3.141592653589793; }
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
				while (!ops.empty() && ops.top() != "(") {
					out.pb(ops.top());
					ops.pop();
				}
				if (!ops.empty()) ops.pop();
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
	NP::Ptr rdParseExpr(const std::vector<std::string>& tokens, size_t& pos, bool& ok) {
		NP::Ptr left = rdParseTerm(tokens, pos, ok);
		if (!ok) return nullptr;

		while (pos < tokens.size() && (tokens[pos] == "+" || tokens[pos] == "-")) {
			std::string op = tokens[pos++];
			NP::Ptr right = rdParseTerm(tokens, pos, ok);
			if (!ok) return nullptr;

			if (op == "+") {
				left = std::make_shared<NP::Addition>(std::move(left), std::move(right));
			}
			else {
				left = std::make_shared<NP::Subtraction>(std::move(left), std::move(right));
			}
		}
		return left;
	}

	// term -> unary ( ('*' | '/') unary )*
	NP::Ptr rdParseTerm(const std::vector<std::string>& tokens, size_t& pos, bool& ok) {
		NP::Ptr left = rdParseUnary(tokens, pos, ok);
		if (!ok) return nullptr;

		while (pos < tokens.size() && (tokens[pos] == "*" || tokens[pos] == "/")) {
			std::string op = tokens[pos++];
			NP::Ptr right = rdParseUnary(tokens, pos, ok);
			if (!ok) return nullptr;

			if (op == "*") {
				left = std::make_shared<NP::Multiplication>(std::move(left), std::move(right));
			}
			else {
				left = std::make_shared<NP::Division>(std::move(left), std::move(right));
			}
		}
		return left;
	}

	// unary -> ('+' | '-') unary | primary
	NP::Ptr rdParseUnary(const std::vector<std::string>& tokens, size_t& pos, bool& ok) {
		if (pos < tokens.size() && tokens[pos] == "+") {
			pos++;
			return rdParseUnary(tokens, pos, ok);
		}
		if (pos < tokens.size() && tokens[pos] == "-") {
			pos++;
			NP::Ptr operand = rdParseUnary(tokens, pos, ok);
			if (!ok) return nullptr;

			auto sub = std::make_shared<NP::Subtraction>(std::make_shared<NP::Whole>(0), std::move(operand));
			return std::make_shared<NP::Parenthesis>(std::move(sub));
		}
		return rdParsePrimary(tokens, pos, ok);
	}

	// primary -> '(' expr ')' | 'ROOT' '(' expr ',' expr ')' | 'POWER' '(' expr ',' expr ')' | 'PI' | number
	NP::Ptr rdParsePrimary(const std::vector<std::string>& tokens, size_t& pos, bool& ok) {
		if (pos >= tokens.size()) {
			ok = false;
			return nullptr;
		}

		const std::string& tok = tokens[pos];

		if (tok == "(") {
			pos++;
			NP::Ptr inner = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ")", ok)) return nullptr;

			return std::make_shared<NP::Parenthesis>(std::move(inner));
		}

		if (tok == "ROOT") {
			pos++;
			if (!expectToken(tokens, pos, "(", ok)) return nullptr;
			NP::Ptr val = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ",", ok)) return nullptr;
			NP::Ptr nth = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ")", ok)) return nullptr;

			return std::make_shared<NP::Root>(std::move(val), std::move(nth));
		}

		if (tok == "POWER") {
			pos++;
			if (!expectToken(tokens, pos, "(", ok)) return nullptr;
			NP::Ptr val = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ",", ok)) return nullptr;
			NP::Ptr nth = rdParseExpr(tokens, pos, ok);
			if (!ok || !expectToken(tokens, pos, ")", ok)) return nullptr;

			return std::make_shared<NP::Power>(std::move(val), std::move(nth));
		}

		if (tok == "PI") {
			pos++;
			return std::make_shared<NP::PI>();
		}

		if (isValidWhole(tok)) {
			pos++;
			try {
				return std::make_shared<NP::Whole>(std::stoll(tok));
			}
			catch (...) {
				try {
					return std::make_shared<NP::Decimal>(std::stod(tok));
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
				return std::make_shared<NP::Decimal>(std::stod(tok));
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
			Value.reset();
			return false;
		}

		size_t pos = 0;
		bool ok = true;
		NP::Ptr root = rdParseExpr(tokens, pos, ok);

		if (!ok || pos != tokens.size() || !root) {
			Value.reset();
			return false;
		}

		Value = std::move(root);
		return true;
	}

public:
	NP::Ptr Value;

	Var() = default;
	Var(std::nullptr_t) : Value(nullptr) {}
	Var(int a) : Value(std::make_shared<NP::Whole>(a)) {}
	Var(long long a) : Value(std::make_shared<NP::Whole>(a)) {}

	Var(float a) : Value(std::make_shared<NP::Decimal>(a)) {}
	Var(double a) : Value(std::make_shared<NP::Decimal>(a)) {}

	Var(NP::Ptr np) : Value(std::move(np)) {}
	explicit Var(NP::Primitive* np) : Value(np) {}

	Var(std::string in) { genFromText(in); }

	Var(const Var&) = default;
	Var(Var&&) noexcept = default;
	Var& operator=(const Var&) = default;
	Var& operator=(Var&&) noexcept = default;
	~Var() = default;

	void printStr() const {
		if (Value) {
			std::cout << Value->strValue();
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

		//4 transform tokens to NP structure
		if (!recursiveDescent(tokens)) return 0;

		return 1;
	}

	double val() const {
		return Value ? Value->dbValue() : 0.0;
	}

	Var operator+(const Var& other) const {
		return Var(std::make_shared<NP::Addition>(Value, other.Value));
	}

	Var operator-(const Var& other) const {
		return Var(std::make_shared<NP::Subtraction>(Value, other.Value));
	}

	Var operator*(const Var& other) const {
		return Var(std::make_shared<NP::Multiplication>(Value, other.Value));
	}

	Var operator/(const Var& other) const {
		return Var(std::make_shared<NP::Division>(Value, other.Value));
	}

	Var& operator=(double a) {
		Value = std::make_shared<NP::Decimal>(a);
		return *this;
	}

	Var& operator=(float a) {
		Value = std::make_shared<NP::Decimal>(a);
		return *this;
	}

	Var& operator=(ll a) {
		Value = std::make_shared<NP::Whole>(a);
		return *this;
	}

	Var& operator=(int a) {
		Value = std::make_shared<NP::Whole>(a);
		return *this;
	}

	Var sqrt() const {
		return Var(std::make_shared<NP::Root>(Value, std::make_shared<NP::Whole>(2)));
	}
};