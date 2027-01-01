export module parser;

import std;
import error;
import tokenizer;

export namespace snakelet {

struct Node;

struct NodeInteger {
  std::int64_t value;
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

struct NodeFunctionCall {
  std::string name;
  std::vector<std::unique_ptr<Node>> args;
};

struct NodeFunction {
  std::string_view name;
};

struct NodeProgram {
  std::vector<std::unique_ptr<Node>> blocks;
};

struct Node {
  std::variant<NodeInteger, NodeFloat, NodeString, NodeIdentifier, NodeNegate, NodeAdd, NodeMinus,
               NodeMultiply, NodeDivide, NodeFunctionCall, NodeFunction, NodeProgram>
      as;
};

class Parser {
private:
  Tokenizer tokenizer;

public:
  explicit Parser(std::string_view source) : tokenizer(source) {}

  std::expected<std::unique_ptr<Node>, Error> parse() {
    auto blocks = std::vector<std::unique_ptr<Node>>();
    auto next_token = tokenizer.peek();
    while (next_token && next_token->type != TokenType::Eof) {
      auto block = parse_expression();
      if (!block) {
        return std::unexpected(block.error());
      }
      blocks.emplace_back(std::move(*block));
      next_token = tokenizer.peek();
      while (next_token && next_token->type == TokenType::Newline) {
        std::ignore = tokenizer.next();
        next_token = tokenizer.peek();
      }
    }
    if (!next_token) {
      return std::unexpected(next_token.error());
    }
    auto node = std::make_unique<Node>();
    node->as = NodeProgram{.blocks = std::move(blocks)};
    return node;
  }

private:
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
      std::int64_t value = 0;
      auto result =
          std::from_chars(token->text.data(), token->text.data() + token->text.size(), value);
      if (result.ec != std::errc()) {
        return std::unexpected(
            Error{ErrorCode::IntegerTooLarge, "integer is too large", token->line});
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
};

}  // namespace snakelet
