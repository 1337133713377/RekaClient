#include "Expression.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <optional>
#include <unordered_map>

namespace Expression {

    namespace detail {

        enum class Function : uint8_t {
            ColorRange, ColorRangeInverse, ColorGradient, ColorGradientInverse,
            If, Percent, Round, Clamp, Rgb, Hex, Min, Max, Abs, Floor, Ceil, Upper, Lower
        };

        struct FunctionInfo {
            std::string_view name;
            Function id;
            size_t arguments;
        };

        constexpr std::array functions{
            FunctionInfo{"colorRange", Function::ColorRange, 3},
            FunctionInfo{"colorRangeInverse", Function::ColorRangeInverse, 3},
            FunctionInfo{"colorGradient", Function::ColorGradient, 3},
            FunctionInfo{"colorGradientInverse", Function::ColorGradientInverse, 3},
            FunctionInfo{"if", Function::If, 3},
            FunctionInfo{"percent", Function::Percent, 2},
            FunctionInfo{"round", Function::Round, 2},
            FunctionInfo{"clamp", Function::Clamp, 3},
            FunctionInfo{"rgb", Function::Rgb, 3},
            FunctionInfo{"hex", Function::Hex, 1},
            FunctionInfo{"min", Function::Min, 2},
            FunctionInfo{"max", Function::Max, 2},
            FunctionInfo{"abs", Function::Abs, 1},
            FunctionInfo{"floor", Function::Floor, 1},
            FunctionInfo{"ceil", Function::Ceil, 1},
            FunctionInfo{"upper", Function::Upper, 1},
            FunctionInfo{"lower", Function::Lower, 1},
        };

        // These names evaluate to their own tag, which TextFormat turns into a color.
        constexpr std::array<std::string_view, 12> colorNames{
            "red", "green", "blue", "yellow", "orange", "purple", "pink", "cyan", "white", "black", "gray", "reset"
        };

        // Both bound the recursion, so a silly label cannot overflow the render thread's stack.
        constexpr size_t maxDepth = 64;
        constexpr size_t maxNodes = 256;

        bool isDigit(char c) { return c >= '0' && c <= '9'; }
        bool isNameStart(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

        std::string colorTag(double r, double g, double b) {
            constexpr char digits[] = "0123456789abcdef";
            std::string tag = "{#";
            for (const double channel : {r, g, b}) {
                const int value = std::isnan(channel) ? 0 : static_cast<int>(std::clamp(channel, 0.0, 255.0));
                tag += digits[value >> 4];
                tag += digits[value & 15];
            }
            tag += '}';
            return tag;
        }

        void appendNumber(std::string& out, double number, int decimals) {
            char buffer[64];
            const auto format = std::abs(number) < 1e15 ? std::chars_format::fixed : std::chars_format::general;
            const auto result = std::to_chars(buffer, buffer + sizeof(buffer), number, format, decimals);
            if (result.ec == std::errc{}) out.append(buffer, result.ptr);
        }

        /// Recursive-descent parser for the inside of one {...} segment.
        class Parser {
        public:
            Parser(std::string_view source, std::vector<Node>& nodes) : source(source), nodes(nodes) {}

            std::optional<uint16_t> parse() {
                const auto root = conditional();
                skipSpaces();
                return root && position == source.size() ? root : std::nullopt;
            }

        private:
            using Result = std::optional<uint16_t>;

            std::string_view source;
            std::vector<Node>& nodes;
            size_t position = 0;
            size_t depth = 0;

            void skipSpaces() {
                while (position < source.size() && (source[position] == ' ' || source[position] == '\t')) ++position;
            }

            bool accept(std::string_view token) {
                skipSpaces();
                if (!source.substr(position).starts_with(token)) return false;
                position += token.size();
                return true;
            }

            Result add(Op op, std::initializer_list<uint16_t> children) {
                Node node;
                node.op = op;
                node.children = children;
                return add(std::move(node));
            }

            Result add(Node node) {
                if (nodes.size() >= maxNodes) return std::nullopt;
                nodes.push_back(std::move(node));
                return static_cast<uint16_t>(nodes.size() - 1);
            }

            Result conditional() {
                if (++depth > maxDepth) return std::nullopt;
                Result result = binary(0);
                if (result && accept("?")) {
                    const Result yes = conditional();
                    if (!yes || !accept(":")) return std::nullopt;
                    const Result no = conditional();
                    if (!no) return std::nullopt;
                    result = add(Op::Conditional, {*result, *yes, *no});
                }
                --depth;
                return result;
            }

            struct BinaryOperator {
                std::string_view token;
                Op op;
                int precedence;
            };

            // Longer tokens come first so "<=" is not read as "<".
            static constexpr std::array binaryOperators{
                BinaryOperator{"||", Op::Or, 1}, BinaryOperator{"&&", Op::And, 2},
                BinaryOperator{"==", Op::Equal, 3}, BinaryOperator{"!=", Op::NotEqual, 3},
                BinaryOperator{"<=", Op::LessEqual, 4}, BinaryOperator{">=", Op::GreaterEqual, 4},
                BinaryOperator{"<", Op::Less, 4}, BinaryOperator{">", Op::Greater, 4},
                BinaryOperator{"+", Op::Add, 5}, BinaryOperator{"-", Op::Subtract, 5},
                BinaryOperator{"*", Op::Multiply, 6}, BinaryOperator{"/", Op::Divide, 6},
                BinaryOperator{"%", Op::Modulo, 6}, BinaryOperator{"^", Op::Power, 7},
            };

            Result binary(int minimum) {
                Result left = unary();
                while (left) {
                    skipSpaces();
                    const auto match = std::ranges::find_if(binaryOperators, [&](const BinaryOperator& candidate) {
                        return candidate.precedence > minimum && source.substr(position).starts_with(candidate.token);
                    });
                    if (match == binaryOperators.end()) return left;
                    position += match->token.size();
                    // Power is right-associative: 2^3^2 is 2^(3^2).
                    const Result right = binary(match->op == Op::Power ? match->precedence - 1 : match->precedence);
                    if (!right) return std::nullopt;
                    left = add(match->op, {*left, *right});
                }
                return left;
            }

            Result unary() {
                if (++depth > maxDepth) return std::nullopt;
                Result result;
                if (accept("-")) {
                    const Result operand = unary();
                    result = operand ? add(Op::Negate, {*operand}) : std::nullopt;
                } else if (accept("!")) {
                    const Result operand = unary();
                    result = operand ? add(Op::Not, {*operand}) : std::nullopt;
                } else {
                    result = primary();
                }
                --depth;
                return result;
            }

            Result primary() {
                if (accept("(")) {
                    const Result inner = conditional();
                    return inner && accept(")") ? inner : std::nullopt;
                }
                if (position >= source.size()) return std::nullopt;
                const char c = source[position];
                if (c == '"' || c == '\'') return text(c);
                if (isDigit(c) || c == '.') return number();
                if (isNameStart(c)) return name();
                return std::nullopt;
            }

            Result text(char quote) {
                Node node;
                node.op = Op::Text;
                for (++position; position < source.size(); ++position) {
                    char c = source[position];
                    if (c == quote) {
                        ++position;
                        return add(std::move(node));
                    }
                    if (c == '\\' && position + 1 < source.size()) c = source[++position];
                    node.text += c;
                }
                return std::nullopt;
            }

            Result number() {
                Node node;
                const char* begin = source.data() + position;
                const auto result = std::from_chars(begin, source.data() + source.size(), node.number);
                if (result.ec != std::errc{}) return std::nullopt;
                position += static_cast<size_t>(result.ptr - begin);
                return add(std::move(node));
            }

            Result name() {
                const size_t begin = position;
                while (position < source.size() && (isNameStart(source[position]) || isDigit(source[position]))) ++position;
                const std::string_view identifier = source.substr(begin, position - begin);

                if (accept("(")) return call(identifier);

                Node node;
                if (identifier == "value" || identifier == "v" || identifier == "val" ||
                    identifier == "VALUE" || identifier == "Value") {
                    node.op = Op::Input;
                } else if (identifier == "true" || identifier == "false") {
                    node.number = identifier == "true" ? 1.0 : 0.0;
                } else if (std::ranges::find(colorNames, identifier) != colorNames.end()) {
                    node.op = Op::Text;
                    node.text = "{" + std::string(identifier) + "}";
                } else {
                    return std::nullopt;
                }
                return add(std::move(node));
            }

            Result call(std::string_view identifier) {
                const auto function = std::ranges::find(functions, identifier, &FunctionInfo::name);
                if (function == functions.end()) return std::nullopt;

                Node node;
                node.op = Op::Call;
                node.function = static_cast<uint8_t>(function->id);
                if (!accept(")")) {
                    do {
                        const Result argument = conditional();
                        if (!argument) return std::nullopt;
                        node.children.push_back(*argument);
                    } while (accept(","));
                    if (!accept(")")) return std::nullopt;
                }
                return node.children.size() == function->arguments ? add(std::move(node)) : std::nullopt;
            }
        };

        /// Index of the brace closing the one at `open`, ignoring braces inside quoted text.
        size_t closingBrace(std::string_view source, size_t open) {
            char quote = 0;
            for (size_t i = open + 1; i < source.size(); ++i) {
                const char c = source[i];
                if (quote) {
                    if (c == '\\') ++i;
                    else if (c == quote) quote = 0;
                } else if (c == '"' || c == '\'') {
                    quote = c;
                } else if (c == '}') {
                    return i;
                }
            }
            return source.find('}', open);
        }
    }

    Value Value::fromNumber(double number) {
        Value value;
        value.number = number;
        return value;
    }

    Value Value::fromText(std::string text) {
        Value value;
        value.text = std::move(text);
        value.isNumber = false;
        value.hasText = true;
        return value;
    }

    Value Value::fromBool(bool value) { return fromNumber(value ? 1.0 : 0.0); }

    bool Value::truthy() const { return isNumber ? number != 0.0 : !text.empty(); }

    void Value::appendTo(std::string& out) const {
        if (hasText) {
            out += text;
            return;
        }
        const size_t begin = out.size();
        detail::appendNumber(out, number, 2);
        // 45.00 -> 45, 3.50 -> 3.5
        if (out.find('.', begin) != std::string::npos) {
            while (out.back() == '0') out.pop_back();
            if (out.back() == '.') out.pop_back();
        }
    }

    Template::Template(std::string_view source) {
        size_t position = 0;
        std::string literal;
        const auto flush = [&] {
            if (literal.empty()) return;
            segments.push_back({std::move(literal), -1});
            literal.clear();
        };

        while (position < source.size()) {
            const size_t open = source.find('{', position);
            const size_t close = open == std::string_view::npos ? open : detail::closingBrace(source, open);
            if (close == std::string_view::npos) break;

            literal += source.substr(position, open - position);
            const size_t rollback = nodes.size();
            if (const auto root = detail::Parser(source.substr(open + 1, close - open - 1), nodes).parse()) {
                flush();
                segments.push_back({{}, *root});
            } else {
                nodes.resize(rollback);
                literal += source.substr(open, close - open + 1);
            }
            position = close + 1;
        }
        literal += source.substr(std::min(position, source.size()));
        flush();
    }

    void Template::render(std::string& out, const Value& input) const {
        for (const Segment& segment : segments) {
            if (segment.root < 0) out += segment.literal;
            else if (nodes[segment.root].op == Op::Input) input.appendTo(out);
            else evaluate(static_cast<uint16_t>(segment.root), input).appendTo(out);
        }
    }

    Value Template::evaluate(uint16_t index, const Value& input) const {
        const Node& node = nodes[index];
        switch (node.op) {
            case Op::Number: return Value::fromNumber(node.number);
            case Op::Text: return Value::fromText(node.text);
            case Op::Input: return input;
            case Op::Negate: return Value::fromNumber(-evaluate(node.children[0], input).number);
            case Op::Not: return Value::fromBool(!evaluate(node.children[0], input).truthy());
            case Op::And: return Value::fromBool(evaluate(node.children[0], input).truthy() && evaluate(node.children[1], input).truthy());
            case Op::Or: return Value::fromBool(evaluate(node.children[0], input).truthy() || evaluate(node.children[1], input).truthy());
            case Op::Conditional: return evaluate(node.children[evaluate(node.children[0], input).truthy() ? 1 : 2], input);
            case Op::Call: return call(node, input);
            default: break;
        }

        const Value left = evaluate(node.children[0], input);
        const Value right = evaluate(node.children[1], input);
        const bool numeric = left.isNumber && right.isNumber;

        switch (node.op) {
            case Op::Add: {
                if (numeric) return Value::fromNumber(left.number + right.number);
                std::string text;
                left.appendTo(text);
                right.appendTo(text);
                return Value::fromText(std::move(text));
            }
            case Op::Subtract: return Value::fromNumber(left.number - right.number);
            case Op::Multiply: return Value::fromNumber(left.number * right.number);
            case Op::Divide: return Value::fromNumber(right.number == 0.0 ? 0.0 : left.number / right.number);
            case Op::Modulo: return Value::fromNumber(right.number == 0.0 ? 0.0 : std::fmod(left.number, right.number));
            case Op::Power: return Value::fromNumber(std::pow(left.number, right.number));
            case Op::Equal: return Value::fromBool(numeric ? left.number == right.number : left.text == right.text);
            case Op::NotEqual: return Value::fromBool(numeric ? left.number != right.number : left.text != right.text);
            case Op::Less: return Value::fromBool(left.number < right.number);
            case Op::LessEqual: return Value::fromBool(left.number <= right.number);
            case Op::Greater: return Value::fromBool(left.number > right.number);
            case Op::GreaterEqual: return Value::fromBool(left.number >= right.number);
            default: return {};
        }
    }

    Value Template::call(const Node& node, const Value& input) const {
        using detail::Function;
        const auto function = static_cast<Function>(node.function);
        if (function == Function::If) return evaluate(node.children[evaluate(node.children[0], input).truthy() ? 1 : 2], input);

        std::array<Value, 3> arguments;
        for (size_t i = 0; i < node.children.size(); ++i) arguments[i] = evaluate(node.children[i], input);
        const double a = arguments[0].number, b = arguments[1].number, c = arguments[2].number;

        const auto gradient = [&](bool inverse) {
            const double span = c > b ? c - b : 1.0;
            const double t = std::clamp((a - b) / span, 0.0, 1.0);
            return Value::fromText(inverse ? detail::colorTag((1.0 - t) * 255.0, t * 255.0, 0.0)
                                           : detail::colorTag(t * 255.0, (1.0 - t) * 255.0, 0.0));
        };

        switch (function) {
            case Function::ColorRange: return Value::fromText(a <= b ? "{green}" : a <= c ? "{yellow}" : "{red}");
            case Function::ColorRangeInverse: return Value::fromText(a <= b ? "{red}" : a <= c ? "{yellow}" : "{green}");
            case Function::ColorGradient: return gradient(false);
            case Function::ColorGradientInverse: return gradient(true);
            case Function::Percent: return Value::fromNumber(b == 0.0 ? 0.0 : std::clamp(std::round(a / b * 100.0), 0.0, 100.0));
            case Function::Round: {
                Value rounded = Value::fromNumber(a);
                detail::appendNumber(rounded.text, a, static_cast<int>(std::clamp(b, 0.0, 6.0)));
                rounded.hasText = true;
                return rounded;
            }
            case Function::Clamp: return Value::fromNumber(b <= c ? std::clamp(a, b, c) : a);
            case Function::Rgb: return Value::fromText(detail::colorTag(a, b, c));
            case Function::Hex: {
                std::string code = arguments[0].text;
                if (!code.starts_with('#')) code.insert(code.begin(), '#');
                return Value::fromText("{" + code + "}");
            }
            case Function::Min: return Value::fromNumber(std::min(a, b));
            case Function::Max: return Value::fromNumber(std::max(a, b));
            case Function::Abs: return Value::fromNumber(std::abs(a));
            case Function::Floor: return Value::fromNumber(std::floor(a));
            case Function::Ceil: return Value::fromNumber(std::ceil(a));
            case Function::Upper:
            case Function::Lower: {
                std::string text;
                arguments[0].appendTo(text);
                const bool upper = function == Function::Upper;
                for (char& character : text) {
                    if (upper && character >= 'a' && character <= 'z') character -= 32;
                    else if (!upper && character >= 'A' && character <= 'Z') character += 32;
                }
                return Value::fromText(std::move(text));
            }
            default: return {};
        }
    }

    const Template& compile(const std::string& source) {
        // Typing in the settings text box produces one label per keystroke, hence the size limit.
        thread_local std::unordered_map<std::string, Template> cache;
        if (const auto found = cache.find(source); found != cache.end()) return found->second;
        if (cache.size() >= 256) cache.clear();
        return cache.emplace(source, Template(source)).first->second;
    }
}
