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

struct NodeMultiply {
  std::unique_ptr<Node> left;
  std::unique_ptr<Node> right;
};

struct NodeDivide {
  std::unique_ptr<Node> left;
  std::unique_ptr<Node> right;
};

struct NodeInteger {
  int value;
};

struct NodeFloat {
  double value;
};

struct NodeString {
  std::string value;
};

struct NodeIdentifier {
  std::string name;
};

struct Node {
  std::variant<NodeFunction, NodeInteger, NodeFloat, NodeString, NodeIdentifier, NodeNegate,
               NodeAdd, NodeMinus, NodeMultiply, NodeDivide>
      as;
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
      auto inner_expression = parse_addition_or_subtraction();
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

    if (token->type == TokenType::Float) {
      double value = 0;
      std::from_chars(token->text.data(), token->text.data() + token->text.size(), value);
      node->as = NodeFloat{.value = value};
      return node;
    }

    if (token->type == TokenType::String) {
      node->as = NodeString{.value = std::string(token->text.substr(1, token->text.size() - 2))};
      return node;
    }

    if (token->type == TokenType::Identifier) {
      node->as = NodeIdentifier{.name = std::string(token->text.substr(0, token->text.size()))};
      return node;
    }

    return std::unexpected(Error{ErrorCode::UnexpectedToken, "unexpected token", token->line});
  }

  std::expected<std::unique_ptr<Node>, Error> parse_multiplication_or_division() {
    auto right = parse_value();
    if (!right) {
      return std::unexpected(right.error());
    }
    auto after_right = tokenizer.peek();

    constexpr std::array operators = {TokenType::Star, TokenType::Slash};

    while (after_right && std::ranges::contains(operators, after_right->type)) {
      std::ignore = tokenizer.next();
      auto next_value = parse_value();
      if (!next_value) {
        return std::unexpected(next_value.error());
      }
      auto operation = std::make_unique<Node>();
      if (after_right->type == TokenType::Star) {
        operation->as = NodeMultiply{.left = std::move(*right), .right = std::move(*next_value)};
      } else if (after_right->type == TokenType::Slash) {
        operation->as = NodeDivide{.left = std::move(*right), .right = std::move(*next_value)};
      }
      right = std::move(operation);
      after_right = tokenizer.peek();
    }
    return right;
  }

  std::expected<std::unique_ptr<Node>, Error> parse_addition_or_subtraction() {
    // do all * and / first before + or -
    auto root = parse_multiplication_or_division();

    if (!root) {
      return std::unexpected(root.error());
    }

    auto next_token = tokenizer.peek();

    constexpr std::array operators = {TokenType::Plus, TokenType::Minus};

    while (next_token && std::ranges::contains(operators, next_token->type)) {
      std::ignore = tokenizer.next();
      auto right = parse_multiplication_or_division();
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

public:
  explicit Parser(std::string_view source) : tokenizer(source) {}

  std::expected<std::unique_ptr<Node>, Error> parse() {
    return parse_addition_or_subtraction();
  }
};

}  // namespace snakelet
