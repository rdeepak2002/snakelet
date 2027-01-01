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

struct NodeAdd {
  std::unique_ptr<Node> left;
  std::unique_ptr<Node> right;
};

struct NodeInteger {
  int value;
};

struct Node {
  std::variant<NodeFunction, NodeInteger, NodeNegate, NodeAdd> as;
};

class Parser {
private:
  Tokenizer tokenizer;

  std::expected<std::unique_ptr<Node>, Error> parse_value() {
    auto token = tokenizer.next();

    if (!token) {
      return std::unexpected(token.error());
    }

    auto node = std::make_unique<Node>();

    if (token->type == TokenType::Minus) {
      auto child = parse_value();
      if (!child) {
        return std::unexpected(child.error());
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

public:
  explicit Parser(std::string_view source) : tokenizer(source) {}

  std::expected<std::unique_ptr<Node>, Error> parse() {
    auto node = parse_value();

    if (!node) {
      return std::unexpected(node.error());
    }

    auto next_token = tokenizer.peek();

    while (next_token && next_token->type == TokenType::Plus) {
      tokenizer.next();
      auto right = parse_value();
      if (!right) {
        return std::unexpected(right.error());
      }
      auto new_node = std::make_unique<Node>();
      new_node->as = NodeAdd{.left = std::move(*node), .right = std::move(*right)};
      node = std::move(new_node);
      next_token = tokenizer.peek();
    }

    if (!next_token) {
      return std::unexpected(next_token.error());
    }

    return node;
  }
};

}  // namespace snakelet
