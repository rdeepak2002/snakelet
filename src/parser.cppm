export module parser;

import std;
import error;
import tokenizer;

export namespace snakelet {

struct Node;

struct NodeFunction {
  std::string_view name;
};

struct NodeNegate {
  std::unique_ptr<Node> child;
};

struct NodeInteger {
  int value;
};

struct Node {
  std::variant<NodeFunction, NodeInteger, NodeNegate> as;
};

class Parser {
private:
  Tokenizer tokenizer;

public:
  explicit Parser(std::string_view source) : tokenizer(source) {}

  std::expected<std::unique_ptr<Node>, Error> parse() {
    auto token = tokenizer.scan();

    if (!token) {
      return std::unexpected(token.error());
    }

    auto node = std::make_unique<Node>();

    if (token->type == TokenType::Minus) {
      auto child = parse();
      if (!child) {
        return child;
      }
      node->as = NodeNegate{.child = std::move(*child)};
      return node;
    }

    if (token->type == TokenType::Integer) {
      int value = 0;
      for (std::size_t i = 0; i < token->text.size(); ++i) {
        value = value * 10 + (token->text[i] - '0');
      }
      node->as = NodeInteger{.value = value};
      return node;
    }

    return std::unexpected(Error{ErrorCode::UnexpectedToken, "unexpected token", token->line});
  }
};

}  // namespace snakelet
