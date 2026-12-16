#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include "utility/num.h"
#include "utility/globalSettings.h"
#include "render/rendertask.h"

class MathText {
public:
	struct MathBox {
		float width = 0.0f;
		float ascent = 0.0f;  // wysokosc nad linia bazowa (baselineY)
		float descent = 0.0f; // glebokosc ponizej linii bazowej (baselineY)

		float totalHeight() const { return ascent + descent; }
	};

	// Dzieli string zawierajacy opcjonalne znaczniki $...$ (lub pojedynczy wiodacy $) na segmenty tekst/matematyka.
	static std::vector<TooltipPart> parseString(const std::string& input) {
		std::vector<TooltipPart> result;
		if (input.empty()) return result;

		size_t pos = 0;
		while (pos < input.size()) {
			size_t dollar = input.find('$', pos);
			if (dollar == std::string::npos) {
				result.push_back(TooltipPart::Text(input.substr(pos)));
				break;
			}

			if (dollar > pos) {
				result.push_back(TooltipPart::Text(input.substr(pos, dollar - pos)));
			}

			size_t nextDollar = input.find('$', dollar + 1);
			std::string snippet;
			if (nextDollar == std::string::npos) {
				// Pojedynczy znak '$' -> cala reszta stringa jest wzorem matematycznym
				snippet = input.substr(dollar + 1);
				pos = input.size();
			}
			else {
				snippet = input.substr(dollar + 1, nextDollar - dollar - 1);
				pos = nextDollar + 1;
			}

			if (!snippet.empty()) {
				Var v;
				if (v.genFromText(snippet) && v.Value) {
					result.push_back(TooltipPart::Math(v.Value));
				}
				else {
					result.push_back(TooltipPart::Text(snippet));
				}
			}
		}

		return result;
	}

	static MathBox measureParts(const std::vector<TooltipPart>& parts, const sf::Font& font, unsigned int fontSize) {
		MathBox total;
		for (const auto& part : parts) {
			MathBox b = part.expr
				? measureNode(part.expr, font, fontSize)
				: measureText(toSfString(part.text), font, fontSize);
			total.width += b.width;
			total.ascent = std::max(total.ascent, b.ascent);
			total.descent = std::max(total.descent, b.descent);
		}
		return total;
	}

	static void drawRoundedRect(
		sf::RenderTarget& target,
		float x,
		float y,
		float width,
		float height,
		float radius,
		const sf::Color& fillColor,
		const sf::Color& outlineColor,
		float outlineThickness = 1.0f)
	{
		if (width <= 0.0f || height <= 0.0f) return;

		const float r = std::max(0.0f, std::min({ radius, width * 0.5f, height * 0.5f }));
		constexpr int cornerSteps = 8;
		constexpr float pi = 3.14159265358979323846f;

		sf::ConvexShape shape;
		shape.setPointCount(cornerSteps * 4);

		const sf::Vector2f centers[4] = {
			{ x + width - r, y + r },          // prawy gorny
			{ x + width - r, y + height - r }, // prawy dolny
			{ x + r,         y + height - r }, // lewy dolny
			{ x + r,         y + r }           // lewy gorny
		};
		const float startAngles[4] = { -pi * 0.5f, 0.0f, pi * 0.5f, pi };

		std::size_t idx = 0;
		for (int c = 0; c < 4; ++c) {
			for (int i = 0; i < cornerSteps; ++i) {
				const float t = static_cast<float>(i) / static_cast<float>(cornerSteps - 1);
				const float angle = startAngles[c] + t * (pi * 0.5f);
				shape.setPoint(idx++, sf::Vector2f(
					centers[c].x + std::cos(angle) * r,
					centers[c].y + std::sin(angle) * r
				));
			}
		}

		shape.setFillColor(fillColor);
		if (outlineThickness > 0.0f && outlineColor.a > 0) {
			shape.setOutlineColor(outlineColor);
			shape.setOutlineThickness(outlineThickness);
		}
		target.draw(shape);
	}

	// Rysuje zlozony tooltip wycentrowany w poziomie w centerX; topY to gorna krawedz ramki tooltipu.
	static void drawPartsCentered(
		sf::RenderTarget& target,
		const std::vector<TooltipPart>& parts,
		const sf::Font& font,
		unsigned int fontSize,
		float centerX,
		float topY,
		const sf::Color& color = sf::Color::White,
		bool drawBackground = true)
	{
		if (parts.empty()) return;

		const MathBox total = measureParts(parts, font, fontSize);
		const float padX = drawBackground ? GS::Get().TooltipPaddingX : 0.0f;
		const float padY = drawBackground ? GS::Get().TooltipPaddingY : 0.0f;

		if (drawBackground) {
			const float boxW = total.width + 2.0f * padX;
			const float boxH = total.totalHeight() + 2.0f * padY;
			const float boxX = std::round(centerX - boxW * 0.5f);
			const float boxY = std::round(topY);
			drawRoundedRect(
				target,
				boxX, boxY, boxW, boxH,
				GS::Get().TooltipCornerRadius,
				GS::Get().TooltipBgColor,
				GS::Get().TooltipBorderColor,
				1.0f
			);
		}

		float curX = centerX - total.width * 0.5f;
		const float baselineY = topY + padY + total.ascent;

		for (const auto& part : parts) {
			if (part.expr) {
				MathBox b = measureNode(part.expr, font, fontSize);
				drawNode(target, part.expr, font, fontSize, curX, baselineY, color);
				curX += b.width;
			}
			else {
				sf::String s = toSfString(part.text);
				MathBox b = measureText(s, font, fontSize);
				drawText(target, s, font, fontSize, curX, baselineY, color);
				curX += b.width;
			}
		}
	}

	static void drawTooltip(
		sf::RenderTarget& target,
		const RenderTooltip& task,
		const sf::Font& font,
		float topY,
		const sf::Color& color = sf::Color::White)
	{
		const unsigned int size = (task.fontSize > 0) ? task.fontSize : 24u;

		auto drawResolved = [&](const std::vector<TooltipPart>& parts) {
			if (parts.empty()) return;
			float yPos = topY;
			if (task.centerY) {
				const MathBox total = measureParts(parts, font, size);
				const float boxH = total.totalHeight() + 2.0f * GS::Get().TooltipPaddingY;
				yPos = topY - boxH * 0.5f;
			}
			drawPartsCentered(target, parts, font, size, task.x, yPos, color);
		};

		if (!task.parts.empty()) {
			drawResolved(task.parts);
			return;
		}

		if (task.expr) {
			std::vector<TooltipPart> parts;
			if (!task.text.empty()) {
				parts.push_back(TooltipPart::Text(task.text));
			}
			parts.push_back(TooltipPart::Math(task.expr));
			drawResolved(parts);
			return;
		}

		if (!task.text.empty()) {
			drawResolved(parseString(task.text));
		}
	}

	static MathBox measureNode(const NP::Ptr& node, const sf::Font& font, unsigned int fontSize) {
		if (!node) return {};

		// Syntetyczny unarny minus z parsera: (0 - X) lub 0 - X
		if (NP::Ptr negInner = extractUnaryMinus(node)) {
			MathBox minusBox = measureText(sf::String(L"\u2212"), font, fontSize);
			MathBox innerBox = measureNode(negInner, font, fontSize);
			const float gap = std::max(1.0f, fontSize * 0.05f);
			return {
				minusBox.width + gap + innerBox.width,
				std::max(minusBox.ascent, innerBox.ascent),
				std::max(minusBox.descent, innerBox.descent)
			};
		}

		switch (node->getType()) {
		case NP::NodeType::Whole: {
			const auto* w = static_cast<const NP::Whole*>(node.get());
			return measureText(formatWhole(w->Value), font, fontSize);
		}
		case NP::NodeType::Decimal: {
			const auto* d = static_cast<const NP::Decimal*>(node.get());
			return measureText(formatDecimal(d->Value), font, fontSize);
		}
		case NP::NodeType::PI: {
			return measureText(sf::String(L"\u03C0"), font, fontSize);
		}
		case NP::NodeType::Addition: {
			const auto* n = static_cast<const NP::Addition*>(node.get());
			return measureBinary(n->Left, sf::String(L" + "), n->Right, font, fontSize);
		}
		case NP::NodeType::Subtraction: {
			const auto* n = static_cast<const NP::Subtraction*>(node.get());
			return measureBinary(n->Left, sf::String(L" \u2212 "), n->Right, font, fontSize);
		}
		case NP::NodeType::Multiplication: {
			const auto* n = static_cast<const NP::Multiplication*>(node.get());
			return measureBinary(n->Left, sf::String(L" \u00B7 "), n->Right, font, fontSize);
		}
		case NP::NodeType::Division: {
			const auto* n = static_cast<const NP::Division*>(node.get());
			return measureFraction(n->Left, n->Right, font, fontSize);
		}
		case NP::NodeType::Fraction: {
			const auto* n = static_cast<const NP::Fraction*>(node.get());
			return measureFraction(n->Numerator, n->Denominator, font, fontSize);
		}
		case NP::NodeType::Parenthesis: {
			const auto* n = static_cast<const NP::Parenthesis*>(node.get());
			return measureParenthesis(n->Value, font, fontSize);
		}
		case NP::NodeType::Power: {
			const auto* n = static_cast<const NP::Power*>(node.get());
			return measurePower(n->Value, n->Nth, font, fontSize);
		}
		case NP::NodeType::Root: {
			const auto* n = static_cast<const NP::Root*>(node.get());
			return measureRoot(n->Value, n->Nth, font, fontSize);
		}
		default:
			return measureText(toSfString(node->strValue()), font, fontSize);
		}
	}

	static void drawNode(
		sf::RenderTarget& target,
		const NP::Ptr& node,
		const sf::Font& font,
		unsigned int fontSize,
		float x,
		float baselineY,
		const sf::Color& color)
	{
		if (!node) return;

		if (NP::Ptr negInner = extractUnaryMinus(node)) {
			const sf::String minusStr(L"\u2212");
			MathBox minusBox = measureText(minusStr, font, fontSize);
			const float gap = std::max(1.0f, fontSize * 0.05f);
			drawText(target, minusStr, font, fontSize, x, baselineY, color);
			drawNode(target, negInner, font, fontSize, x + minusBox.width + gap, baselineY, color);
			return;
		}

		switch (node->getType()) {
		case NP::NodeType::Whole: {
			const auto* w = static_cast<const NP::Whole*>(node.get());
			drawText(target, formatWhole(w->Value), font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Decimal: {
			const auto* d = static_cast<const NP::Decimal*>(node.get());
			drawText(target, formatDecimal(d->Value), font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::PI: {
			drawText(target, sf::String(L"\u03C0"), font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Addition: {
			const auto* n = static_cast<const NP::Addition*>(node.get());
			drawBinary(target, n->Left, sf::String(L" + "), n->Right, font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Subtraction: {
			const auto* n = static_cast<const NP::Subtraction*>(node.get());
			drawBinary(target, n->Left, sf::String(L" \u2212 "), n->Right, font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Multiplication: {
			const auto* n = static_cast<const NP::Multiplication*>(node.get());
			drawBinary(target, n->Left, sf::String(L" \u00B7 "), n->Right, font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Division: {
			const auto* n = static_cast<const NP::Division*>(node.get());
			drawFraction(target, n->Left, n->Right, font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Fraction: {
			const auto* n = static_cast<const NP::Fraction*>(node.get());
			drawFraction(target, n->Numerator, n->Denominator, font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Parenthesis: {
			const auto* n = static_cast<const NP::Parenthesis*>(node.get());
			drawParenthesis(target, n->Value, font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Power: {
			const auto* n = static_cast<const NP::Power*>(node.get());
			drawPower(target, n->Value, n->Nth, font, fontSize, x, baselineY, color);
			break;
		}
		case NP::NodeType::Root: {
			const auto* n = static_cast<const NP::Root*>(node.get());
			drawRoot(target, n->Value, n->Nth, font, fontSize, x, baselineY, color);
			break;
		}
		default:
			drawText(target, toSfString(node->strValue()), font, fontSize, x, baselineY, color);
			break;
		}
	}

private:
	static sf::String toSfString(const std::string& utf8) {
		return sf::String::fromUtf8(utf8.begin(), utf8.end());
	}

	static sf::String formatWhole(ll v) {
		if (v < 0) {
			// Bezpieczne nawet dla LLONG_MIN poprzez std::to_string i podmiane '-' na U+2212
			std::string s = std::to_string(v);
			sf::String out(L"\u2212");
			out += sf::String(s.substr(1));
			return out;
		}
		return sf::String(std::to_string(v));
	}

	static sf::String formatDecimal(double v) {
		if (std::abs(v) < 1e-12) v = 0.0;
		const bool neg = (v < 0.0);
		std::ostringstream oss;
		oss << std::setprecision(6) << std::abs(v);
		sf::String out;
		if (neg) out += sf::String(L"\u2212");
		out += sf::String(oss.str());
		return out;
	}

	static bool isZeroWhole(const NP::Ptr& node) {
		if (!node || node->getType() != NP::NodeType::Whole) return false;
		return static_cast<const NP::Whole*>(node.get())->Value == 0;
	}

	// Wykrywa wzorzec unarnego minusa wygenerowany przez rdParseUnary: Parenthesis(Subtraction(0, X)) lub Subtraction(0, X)
	static NP::Ptr extractUnaryMinus(const NP::Ptr& node) {
		if (!node) return nullptr;
		NP::Ptr target = node;
		if (target->getType() == NP::NodeType::Parenthesis) {
			target = static_cast<const NP::Parenthesis*>(target.get())->Value;
			if (!target) return nullptr;
		}
		if (target->getType() == NP::NodeType::Subtraction) {
			const auto* sub = static_cast<const NP::Subtraction*>(target.get());
			if (isZeroWhole(sub->Left) && sub->Right) {
				return sub->Right;
			}
		}
		return nullptr;
	}

	// Zdejmuje zbedne zewnetrzne nawiasy (np. wewnatrz licznika/mianownika lub pod pierwiastkiem)
	static NP::Ptr stripOuterParens(const NP::Ptr& node) {
		NP::Ptr cur = node;
		while (cur && cur->getType() == NP::NodeType::Parenthesis && !extractUnaryMinus(cur)) {
			NP::Ptr inner = static_cast<const NP::Parenthesis*>(cur.get())->Value;
			if (!inner) break;
			cur = inner;
		}
		return cur;
	}

	static bool isSquareRootDegree(const NP::Ptr& nth) {
		if (!nth) return true;
		if (nth->getType() == NP::NodeType::Whole) {
			return static_cast<const NP::Whole*>(nth.get())->Value == 2;
		}
		if (nth->getType() == NP::NodeType::Decimal) {
			return std::abs(static_cast<const NP::Decimal*>(nth.get())->Value - 2.0) < 1e-9;
		}
		return false;
	}

	static bool needsParensForPowerBase(const NP::Ptr& base) {
		if (!base) return false;
		if (extractUnaryMinus(base)) return true;
		const NP::NodeType t = base->getType();
		return t == NP::NodeType::Addition ||
			t == NP::NodeType::Subtraction ||
			t == NP::NodeType::Multiplication ||
			t == NP::NodeType::Division ||
			t == NP::NodeType::Fraction ||
			t == NP::NodeType::Power;
	}

	static unsigned int scaledSize(unsigned int fontSize, float factor, unsigned int minSize = 10u) {
		const unsigned int s = static_cast<unsigned int>(std::round(static_cast<float>(fontSize) * factor));
		return std::max(minSize, s);
	}

	static float mathAxisHeight(const sf::Font& font, unsigned int charSize) {
		const sf::FloatRect xBounds = font.getGlyph(L'x', charSize, false).bounds;
		const float mid = -(xBounds.top + xBounds.height * 0.5f);
		return (mid > 1.0f) ? mid : static_cast<float>(charSize) * 0.30f;
	}

	static MathBox measureText(const sf::String& str, const sf::Font& font, unsigned int charSize) {
		if (str.isEmpty()) return {};
		sf::Text t(str, font, charSize);
		const float width = t.findCharacterPos(str.getSize()).x;
		const sf::FloatRect bounds = t.getLocalBounds();
		const float base = static_cast<float>(charSize);
		if (bounds.height > 0.0f) {
			const float ascent = std::max(0.0f, base - bounds.top);
			const float descent = std::max(0.0f, (bounds.top + bounds.height) - base);
			return { width, ascent, descent };
		}
		return { width, base * 0.70f, 0.0f };
	}

	static void drawText(
		sf::RenderTarget& target,
		const sf::String& str,
		const sf::Font& font,
		unsigned int charSize,
		float x,
		float baselineY,
		const sf::Color& color)
	{
		if (str.isEmpty()) return;
		sf::Text t(str, font, charSize);
		t.setFillColor(color);
		t.setPosition(std::round(x), std::round(baselineY - static_cast<float>(charSize)));
		target.draw(t);
	}

	static void drawSegment(
		sf::RenderTarget& target,
		sf::Vector2f a,
		sf::Vector2f b,
		float thickness,
		const sf::Color& color)
	{
		const sf::Vector2f d = b - a;
		const float len = std::hypot(d.x, d.y);
		if (len < 1e-4f) return;

		const float angleDeg = std::atan2(d.y, d.x) * 180.0f / 3.14159265358979323846f;
		sf::RectangleShape rect(sf::Vector2f(len + thickness * 0.6f, thickness));
		rect.setFillColor(color);
		rect.setOrigin(thickness * 0.3f, thickness * 0.5f);
		rect.setPosition(a);
		rect.setRotation(angleDeg);
		target.draw(rect);
	}

	// --- Operatory binarne (+, -, *) ---
	static MathBox measureBinary(
		const NP::Ptr& left,
		const sf::String& op,
		const NP::Ptr& right,
		const sf::Font& font,
		unsigned int fontSize)
	{
		MathBox lb = measureNode(left, font, fontSize);
		MathBox ob = measureText(op, font, fontSize);
		MathBox rb = measureNode(right, font, fontSize);
		return {
			lb.width + ob.width + rb.width,
			std::max({ lb.ascent, ob.ascent, rb.ascent }),
			std::max({ lb.descent, ob.descent, rb.descent })
		};
	}

	static void drawBinary(
		sf::RenderTarget& target,
		const NP::Ptr& left,
		const sf::String& op,
		const NP::Ptr& right,
		const sf::Font& font,
		unsigned int fontSize,
		float x,
		float baselineY,
		const sf::Color& color)
	{
		MathBox lb = measureNode(left, font, fontSize);
		MathBox ob = measureText(op, font, fontSize);
		drawNode(target, left, font, fontSize, x, baselineY, color);
		drawText(target, op, font, fontSize, x + lb.width, baselineY, color);
		drawNode(target, right, font, fontSize, x + lb.width + ob.width, baselineY, color);
	}

	// --- Nawiasy z automatycznym skalowaniem dla wysokich wyrazen (np. ulamkow) ---
	static void computeParenMetrics(
		const MathBox& innerBox,
		const sf::Font& font,
		unsigned int fontSize,
		float& outScaleX,
		float& outScaleY,
		float& outParenWidth)
	{
		MathBox pBox = measureText(sf::String("("), font, fontSize);
		const float baseH = std::max(pBox.totalHeight(), static_cast<float>(fontSize) * 0.85f);
		if (innerBox.totalHeight() > baseH * 1.15f) {
			outScaleY = std::min(3.5f, (innerBox.totalHeight() + 2.0f) / baseH);
			outScaleX = 1.0f + (outScaleY - 1.0f) * 0.18f;
		}
		else {
			outScaleY = 1.0f;
			outScaleX = 1.0f;
		}
		outParenWidth = pBox.width * outScaleX;
	}

	static MathBox measureParenthesis(const NP::Ptr& inner, const sf::Font& font, unsigned int fontSize) {
		MathBox innerBox = measureNode(inner, font, fontSize);
		MathBox pBox = measureText(sf::String("("), font, fontSize);
		float sx = 1.0f, sy = 1.0f, pw = 0.0f;
		computeParenMetrics(innerBox, font, fontSize, sx, sy, pw);
		return {
			pw + innerBox.width + pw,
			std::max(innerBox.ascent, pBox.ascent),
			std::max(innerBox.descent, pBox.descent)
		};
	}

	static void drawScaledParen(
		sf::RenderTarget& target,
		const sf::String& ch,
		const sf::Font& font,
		unsigned int fontSize,
		float x,
		float baselineY,
		const MathBox& innerBox,
		float scaleX,
		float scaleY,
		const sf::Color& color)
	{
		if (scaleY <= 1.01f) {
			drawText(target, ch, font, fontSize, x, baselineY, color);
			return;
		}
		sf::Text t(ch, font, fontSize);
		t.setFillColor(color);
		const sf::FloatRect b = t.getLocalBounds();
		t.setOrigin(b.left, b.top + b.height * 0.5f);
		t.setScale(scaleX, scaleY);
		const float innerMidY = baselineY + (innerBox.descent - innerBox.ascent) * 0.5f;
		t.setPosition(std::round(x), std::round(innerMidY));
		target.draw(t);
	}

	static void drawParenthesis(
		sf::RenderTarget& target,
		const NP::Ptr& inner,
		const sf::Font& font,
		unsigned int fontSize,
		float x,
		float baselineY,
		const sf::Color& color)
	{
		MathBox innerBox = measureNode(inner, font, fontSize);
		float sx = 1.0f, sy = 1.0f, pw = 0.0f;
		computeParenMetrics(innerBox, font, fontSize, sx, sy, pw);
		drawScaledParen(target, sf::String("("), font, fontSize, x, baselineY, innerBox, sx, sy, color);
		drawNode(target, inner, font, fontSize, x + pw, baselineY, color);
		drawScaledParen(target, sf::String(")"), font, fontSize, x + pw + innerBox.width, baselineY, innerBox, sx, sy, color);
	}

	// --- Ulamek / Dzielenie z pozioma kreska ulamkowa ---
	struct FractionLayout {
		bool pullMinus = false;
		NP::Ptr numNode;
		NP::Ptr denNode;
		unsigned int childSize = 18;
		float minusWidth = 0.0f;
		float minusGap = 0.0f;
		float outerMargin = 0.0f;
		float barWidth = 0.0f;
		float barThick = 0.0f;
		float axisH = 0.0f;
		float gap = 0.0f;
		MathBox numBox;
		MathBox denBox;
		MathBox total;
	};

	static FractionLayout layoutFraction(const NP::Ptr& rawNum, const NP::Ptr& rawDen, const sf::Font& font, unsigned int fontSize) {
		FractionLayout fl;
		// Wyciagniecie unarnego minusa z licznika przed kreske ulamkowa: (-PI)/3 -> -(PI/3)
		if (NP::Ptr negNum = extractUnaryMinus(rawNum)) {
			fl.pullMinus = true;
			fl.numNode = stripOuterParens(negNum);
		}
		else {
			fl.numNode = stripOuterParens(rawNum);
		}
		fl.denNode = stripOuterParens(rawDen);

		fl.childSize = scaledSize(fontSize, 0.82f, 10u);
		fl.numBox = measureNode(fl.numNode, font, fl.childSize);
		fl.denBox = measureNode(fl.denNode, font, fl.childSize);

		fl.axisH = mathAxisHeight(font, fontSize);
		fl.barThick = std::max(1.5f, static_cast<float>(fontSize) * 0.065f);
		fl.gap = std::max(2.5f, static_cast<float>(fontSize) * 0.14f);
		const float hPad = std::max(3.0f, static_cast<float>(fontSize) * 0.15f);
		fl.outerMargin = std::max(2.0f, static_cast<float>(fontSize) * 0.08f);
		fl.barWidth = std::max(fl.numBox.width, fl.denBox.width) + 2.0f * hPad;

		MathBox minusBox;
		if (fl.pullMinus) {
			minusBox = measureText(sf::String(L"\u2212"), font, fontSize);
			fl.minusWidth = minusBox.width;
			fl.minusGap = std::max(1.5f, static_cast<float>(fontSize) * 0.08f);
		}

		const float ascent = std::max(
			minusBox.ascent,
			fl.axisH + fl.barThick * 0.5f + fl.gap + fl.numBox.totalHeight()
		);
		const float descent = std::max({
			minusBox.descent,
			0.0f,
			-fl.axisH + fl.barThick * 0.5f + fl.gap + fl.denBox.totalHeight()
		});
		const float width = (fl.pullMinus ? (fl.minusWidth + fl.minusGap) : 0.0f) +
			fl.barWidth + 2.0f * fl.outerMargin;

		fl.total = { width, ascent, descent };
		return fl;
	}

	static MathBox measureFraction(const NP::Ptr& num, const NP::Ptr& den, const sf::Font& font, unsigned int fontSize) {
		return layoutFraction(num, den, font, fontSize).total;
	}

	static void drawFraction(
		sf::RenderTarget& target,
		const NP::Ptr& num,
		const NP::Ptr& den,
		const sf::Font& font,
		unsigned int fontSize,
		float x,
		float baselineY,
		const sf::Color& color)
	{
		const FractionLayout fl = layoutFraction(num, den, font, fontSize);
		float curX = x;
		if (fl.pullMinus) {
			drawText(target, sf::String(L"\u2212"), font, fontSize, curX, baselineY, color);
			curX += fl.minusWidth + fl.minusGap;
		}

		const float barX = curX + fl.outerMargin;
		const float barY = baselineY - fl.axisH;

		const float numX = barX + (fl.barWidth - fl.numBox.width) * 0.5f;
		const float numBaseline = barY - fl.barThick * 0.5f - fl.gap - fl.numBox.descent;
		drawNode(target, fl.numNode, font, fl.childSize, numX, numBaseline, color);

		sf::RectangleShape bar(sf::Vector2f(fl.barWidth, fl.barThick));
		bar.setFillColor(color);
		bar.setPosition(std::round(barX), std::round(barY - fl.barThick * 0.5f));
		target.draw(bar);

		const float denX = barX + (fl.barWidth - fl.denBox.width) * 0.5f;
		const float denBaseline = barY + fl.barThick * 0.5f + fl.gap + fl.denBox.ascent;
		drawNode(target, fl.denNode, font, fl.childSize, denX, denBaseline, color);
	}

	// --- Potega (indeks gorny) ---
	struct PowerLayout {
		bool wrapBase = false;
		NP::Ptr expNode;
		unsigned int expSize = 14;
		float gap = 0.0f;
		float expRaise = 0.0f; // przesuniecie linii bazowej wykladnika w gore wzgledem baselineY
		MathBox baseBox;
		MathBox expBox;
		MathBox total;
	};

	static PowerLayout layoutPower(const NP::Ptr& base, const NP::Ptr& exp, const sf::Font& font, unsigned int fontSize) {
		PowerLayout pl;
		pl.wrapBase = needsParensForPowerBase(base);
		pl.baseBox = pl.wrapBase ? measureParenthesis(base, font, fontSize) : measureNode(base, font, fontSize);
		pl.expNode = stripOuterParens(exp);
		pl.expSize = scaledSize(fontSize, 0.65f, 10u);
		pl.expBox = measureNode(pl.expNode, font, pl.expSize);
		pl.gap = std::max(1.0f, static_cast<float>(fontSize) * 0.05f);
		pl.expRaise = std::max(pl.baseBox.ascent * 0.55f, static_cast<float>(fontSize) * 0.35f) + pl.expBox.descent * 0.25f;

		const float ascent = std::max(pl.baseBox.ascent, pl.expRaise + pl.expBox.ascent);
		const float descent = std::max(pl.baseBox.descent, std::max(0.0f, pl.expBox.descent - pl.expRaise));
		pl.total = { pl.baseBox.width + pl.gap + pl.expBox.width, ascent, descent };
		return pl;
	}

	static MathBox measurePower(const NP::Ptr& base, const NP::Ptr& exp, const sf::Font& font, unsigned int fontSize) {
		return layoutPower(base, exp, font, fontSize).total;
	}

	static void drawPower(
		sf::RenderTarget& target,
		const NP::Ptr& base,
		const NP::Ptr& exp,
		const sf::Font& font,
		unsigned int fontSize,
		float x,
		float baselineY,
		const sf::Color& color)
	{
		const PowerLayout pl = layoutPower(base, exp, font, fontSize);
		if (pl.wrapBase) {
			drawParenthesis(target, base, font, fontSize, x, baselineY, color);
		}
		else {
			drawNode(target, base, font, fontSize, x, baselineY, color);
		}
		drawNode(target, pl.expNode, font, pl.expSize, x + pl.baseBox.width + pl.gap, baselineY - pl.expRaise, color);
	}

	// --- Pierwiastek (4-odcinkowa lamana + opcjonalny stopien dla n != 2) ---
	struct RootLayout {
		bool showIndex = false;
		NP::Ptr valNode;
		NP::Ptr idxNode;
		unsigned int idxSize = 12;
		float stroke = 1.5f;
		float topPad = 3.0f;
		float bottomPad = 1.5f;
		float rightPad = 3.0f;
		float hookW = 4.0f;
		float downW = 5.0f;
		float upW = 6.0f;
		float idxExtraLeft = 0.0f;
		float hookOffsetAboveBase = 0.0f;
		MathBox valBox;
		MathBox idxBox;
		MathBox total;
	};

	static RootLayout layoutRoot(const NP::Ptr& val, const NP::Ptr& nth, const sf::Font& font, unsigned int fontSize) {
		RootLayout rl;
		rl.valNode = stripOuterParens(val);
		rl.idxNode = stripOuterParens(nth);
		rl.showIndex = !isSquareRootDegree(rl.idxNode);

		rl.valBox = measureNode(rl.valNode, font, fontSize);
		rl.stroke = std::max(1.5f, static_cast<float>(fontSize) * 0.065f);
		rl.topPad = std::max(3.5f, static_cast<float>(fontSize) * 0.16f);
		rl.bottomPad = std::max(1.5f, static_cast<float>(fontSize) * 0.06f);
		rl.rightPad = std::max(3.0f, static_cast<float>(fontSize) * 0.12f);

		rl.hookW = std::max(4.0f, static_cast<float>(fontSize) * 0.16f);
		rl.downW = std::max(4.5f, static_cast<float>(fontSize) * 0.20f);
		rl.upW = std::max(6.0f, static_cast<float>(fontSize) * 0.26f);

		const float radTopAboveBase = rl.valBox.ascent + rl.topPad;
		const float radBotBelowBase = rl.valBox.descent + rl.bottomPad;
		const float radH = radTopAboveBase + radBotBelowBase;
		// Wysokosc ramienia haczyka wzgledem baselineY (dodatnia = nad baselineY)
		rl.hookOffsetAboveBase = radTopAboveBase - radH * 0.56f;

		float ascent = radTopAboveBase + rl.stroke;
		if (rl.showIndex) {
			rl.idxSize = scaledSize(fontSize, 0.56f, 9u);
			rl.idxBox = measureNode(rl.idxNode, font, rl.idxSize);
			const float availOverHook = rl.hookW + rl.downW * 0.75f;
			rl.idxExtraLeft = std::max(0.0f, rl.idxBox.width - availOverHook + 1.0f);
			const float idxTopAboveBase = rl.hookOffsetAboveBase + rl.stroke + 2.0f + rl.idxBox.totalHeight();
			ascent = std::max(ascent, idxTopAboveBase);
		}

		const float radW = rl.hookW + rl.downW + rl.upW;
		const float width = rl.idxExtraLeft + radW + rl.stroke + rl.valBox.width + rl.rightPad;
		const float descent = radBotBelowBase + rl.stroke;
		rl.total = { width, ascent, descent };
		return rl;
	}

	static MathBox measureRoot(const NP::Ptr& val, const NP::Ptr& nth, const sf::Font& font, unsigned int fontSize) {
		return layoutRoot(val, nth, font, fontSize).total;
	}

	static void drawRoot(
		sf::RenderTarget& target,
		const NP::Ptr& val,
		const NP::Ptr& nth,
		const sf::Font& font,
		unsigned int fontSize,
		float x,
		float baselineY,
		const sf::Color& color)
	{
		const RootLayout rl = layoutRoot(val, nth, font, fontSize);
		const float radX = x + rl.idxExtraLeft;
		const float topY = baselineY - rl.valBox.ascent - rl.topPad;
		const float botY = baselineY + rl.valBox.descent + rl.bottomPad;
		const float hookY = baselineY - rl.hookOffsetAboveBase;

		const sf::Vector2f p0(radX, hookY + rl.stroke * 1.1f);
		const sf::Vector2f p1(radX + rl.hookW, hookY);
		const sf::Vector2f p2(radX + rl.hookW + rl.downW, botY);
		const sf::Vector2f p3(radX + rl.hookW + rl.downW + rl.upW, topY);
		const sf::Vector2f p4(p3.x + rl.stroke + rl.valBox.width + rl.rightPad, topY);

		drawSegment(target, p0, p1, rl.stroke, color);
		drawSegment(target, p1, p2, rl.stroke * 1.25f, color);
		drawSegment(target, p2, p3, rl.stroke, color);
		drawSegment(target, p3, p4, rl.stroke, color);

		if (rl.showIndex) {
			const float idxRight = radX + rl.hookW + rl.downW * 0.65f;
			const float idxX = idxRight - rl.idxBox.width;
			const float idxBaseline = hookY - rl.stroke - 2.0f - rl.idxBox.descent;
			drawNode(target, rl.idxNode, font, rl.idxSize, idxX, idxBaseline, color);
		}

		drawNode(target, rl.valNode, font, fontSize, p3.x + rl.stroke, baselineY, color);
	}
};
