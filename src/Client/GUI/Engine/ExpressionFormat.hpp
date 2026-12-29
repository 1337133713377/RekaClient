#pragma once

#include <string>

#include "Expression.hpp"

/// Turns HUD label templates into text. TextFormat then turns the resulting color tags into colored segments.
///
///   "FPS: {colorRangeInverse(value, 30, 60)}{value}"   -> "FPS: {yellow}45"
///   "{if(value >= 50, green + \"GOOD\", red + \"LOW\")}" -> "{green}GOOD"
///   "{percent(value, 20)}%"                             -> "75%"
///
/// `value` (also `v` and `val`) is the number shown by the module.
namespace ExpressionFormat {

    inline bool hasExpressions(const std::string& text) {
        return text.find('{') != std::string::npos;
    }

    /// `displayValue` is how the module formatted the number ("0.00", "11:45 PM"); {value} prints it unchanged.
    /// `isNumber` is false when it is not a number at all, such as a server address.
    inline std::string format(const std::string& formatString, double value, const std::string& displayValue, bool isNumber) {
        if (!hasExpressions(formatString)) return formatString;

        Expression::Value input;
        input.number = value;
        input.isNumber = isNumber;
        input.text = displayValue;
        input.hasText = !displayValue.empty();

        std::string out;
        out.reserve(formatString.size() + displayValue.size());
        Expression::compile(formatString).render(out, input);
        return out;
    }
}
