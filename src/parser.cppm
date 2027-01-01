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

struct NodeMinus {
  std::unique_ptr<Node> left;
  std::unique_ptr<Node> right;
};

struct NodeInteger {
  int value;
};

struct Node {
  std::variant<NodeFunction, NodeInteger, NodeNegate, NodeAdd, NodeMinus> as;
};

class Parser {
private:
  Tokenizer tokenizer;

  std::expected<std::unique_ptr<Node>, Error> parse_value() {
    auto token = tokenizer.next();

    if (!token) {
      return std::unexpected(token.error());
    }

    if (token->type == TokenType::LeftParen) {
      auto inner_expression = parse();
      if (!inner_expression) {
        return std::unexpected(inner_expression.error());
      }
      token = tokenizer.next();
      if (!token) {
        return std::unexpected(token.error());
      }
      if (token->type != TokenType::RightParen) {
        return std::unexpected(
            Error{ErrorCode::UnexpectedToken, "missing a closing parenthesis", token->line});
      }
      return inner_expression;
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
    auto root = parse_value();

    if (!root) {
      return std::unexpected(root.error());
    }

    auto next_token = tokenizer.peek();

    constexpr std::array add_operators = {TokenType::Plus, TokenType::Minus};

    while (next_token && std::ranges::contains(add_operators, next_token->type)) {
      std::ignore = tokenizer.next();
      auto right = parse_value();
      if (!right) {
        return std::unexpected(right.error());
      }
      auto operation = std::make_unique<Node>();
      if (next_token->type == TokenType::Plus) {
        operation->as = NodeAdd{.left = std::move(*root), .right = std::move(*right)};
      } else if (next_token->type == TokenType::Minus) {
        operation->as = NodeMinus{.left = std::move(*root), .right = std::move(*right)};
      }
      root = std::move(operation);
      next_token = tokenizer.peek();
    }

    if (!next_token) {
      return std::unexpected(next_token.error());
    }

    return root;
  }
};

}  // namespace snakelet
