#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

/// Small expression language used by HUD labels, e.g. "{colorRangeInverse(value, 30, 60)}{value} FPS".
///
/// A label is parsed once into a Template and then only evaluated, because HUD labels are drawn every frame.
namespace Expression {

    /// A number, a text, or both: `value` is compared as a number but displayed as the module formatted it.
    struct Value {
        double number = 0.0;
        std::string text;
        bool isNumber = true;
        bool hasText = false;

        static Value fromNumber(double number);
        static Value fromText(std::string text);
        static Value fromBool(bool value);

        [[nodiscard]] bool truthy() const;
        void appendTo(std::string& out) const;
    };

    enum class Op : uint8_t {
        Number, Text, Input,
        Negate, Not,
        Add, Subtract, Multiply, Divide, Modulo, Power,
        Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual,
        And, Or, Conditional, Call
    };

    struct Node {
        Op op = Op::Number;
        uint8_t function = 0;
        double number = 0.0;
        std::string text;
        std::vector<uint16_t> children;
    };

    class Template {
    public:
        explicit Template(std::string_view source);

        /// Appends the rendered label to `out`. Segments that are not valid expressions are kept as written,
        /// so color tags such as {#ff8800} reach TextFormat untouched.
        void render(std::string& out, const Value& input) const;

    private:
        struct Segment {
            std::string literal;
            int root = -1;
        };

        std::vector<Node> nodes;
        std::vector<Segment> segments;

        [[nodiscard]] Value evaluate(uint16_t index, const Value& input) const;
        [[nodiscard]] Value call(const Node& node, const Value& input) const;
    };

    /// Returns the compiled form of `source`, parsing it only the first time it is seen on this thread.
    const Template& compile(const std::string& source);
}
