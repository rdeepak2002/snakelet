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

struct NodeFunctionCall {
  std::string name;
  std::vector<std::unique_ptr<Node>> args;
};

struct Node {
  std::variant<NodeFunction, NodeInteger, NodeFloat, NodeString, NodeIdentifier, NodeFunctionCall,
               NodeNegate, NodeAdd, NodeMinus, NodeMultiply, NodeDivide>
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
      auto inner_expression = parse_expression();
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
      auto next_token = tokenizer.peek();
      if (!next_token) {
        return std::unexpected(next_token.error());
      }
      std::string name = std::string(token->text.substr(0, token->text.size()));
      if (next_token->type == TokenType::LeftParen) {
        return parse_function_call(name);
      }
      node->as = NodeIdentifier{.name = name};
      return node;
    }

    return std::unexpected(Error{ErrorCode::UnexpectedToken, "unexpected token", token->line});
  }

  std::expected<std::unique_ptr<Node>, Error> parse_function_call(const std::string &name) {
    std::ignore = tokenizer.next();
    auto next_token = tokenizer.peek();
    if (!next_token) {
      return std::unexpected(next_token.error());
    }
    std::vector<std::unique_ptr<Node>> args;
    while (next_token->type != TokenType::RightParen) {
      auto arg = parse_expression();
      if (!arg) {
        return std::unexpected(arg.error());
      }
      args.emplace_back(std::move(*arg));
      next_token = tokenizer.peek();
      if (!next_token) {
        return std::unexpected(next_token.error());
      }
      if (next_token->type != TokenType::RightParen && next_token->type != TokenType::Comma) {
        return std::unexpected(
            Error{ErrorCode::UnexpectedToken,
                  "expected a comma or closing parenthesis after function call argument",
                  next_token->line});
      }
      if (next_token->type == TokenType::Comma) {
        next_token = tokenizer.next();
      }
    }
    std::ignore = tokenizer.next();
    auto node = std::make_unique<Node>();
    node->as = NodeFunctionCall{.name = name, .args = std::move(args)};
    return node;
  }

  int operator_priority(TokenType type) const {
    switch (type) {
      case TokenType::Plus:
      case TokenType::Minus:
        return 1;
      case TokenType::Star:
      case TokenType::Slash:
        return 2;
      default:
        return 0;
    }
  }

  // uses precedence climbing so * and / are grouped before + and -
  std::expected<std::unique_ptr<Node>, Error> parse_expression(int min_priority = 1) {
    auto root = parse_value();

    if (!root) {
      return std::unexpected(root.error());
    }

    auto next_token = tokenizer.peek();

    while (next_token && operator_priority(next_token->type) >= min_priority) {
      std::ignore = tokenizer.next();
      auto right = parse_expression(operator_priority(next_token->type) + 1);
      if (!right) {
        return std::unexpected(right.error());
      }
      auto operation = std::make_unique<Node>();
      if (next_token->type == TokenType::Plus) {
        operation->as = NodeAdd{.left = std::move(*root), .right = std::move(*right)};
      } else if (next_token->type == TokenType::Minus) {
        operation->as = NodeMinus{.left = std::move(*root), .right = std::move(*right)};
      } else if (next_token->type == TokenType::Star) {
        operation->as = NodeMultiply{.left = std::move(*root), .right = std::move(*right)};
      } else if (next_token->type == TokenType::Slash) {
        operation->as = NodeDivide{.left = std::move(*root), .right = std::move(*right)};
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
    return parse_expression();
  }
};

}  // namespace snakelet
