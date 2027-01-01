export module tokenizer;

import std;
import error;

export namespace snakelet {

enum class TokenType {
  Def,         // 'def' part of defining a function
  Identifier,  // ex: print, main, x, foo, bar, etc. (cannot start with num)
  LeftParen,   // ex: (
  RightParen,  // ex: )
  Colon,       // ex: :
  String,      // ex: "Hello World"
  Integer,     // ex: 123
  Plus,        // ex: +
  Minus,       // ex: -
  Newline,     // new line
  Indent,      // indentation
  Dedent,      // undoing indentation
  Eof          // end of file
};

struct Token {
  TokenType type = TokenType::Eof;
  std::string_view text;
  int line = 1;
};

class Tokenizer {
private:
  std::string_view source = "";
  std::size_t start = 0;
  std::size_t current = 0;
  int line = 1;
  std::array<int, 256> indent_stack{};
  int indent_stack_top = 0;
  int cur_indent_stack_pointer = 0;
  bool bol = true;

  char peek() {
    return current < source.size() ? source[current] : '\0';
  }
public:
  explicit Tokenizer(std::string_view source) : source(source) {}

  std::expected<Token, Error> scan() {
    Token token;
    token.line = line;

    // ignore white space
    while (peek() == ' ') {
      current += 1;
    }

    // no tabs in middle of line
    if (!bol && peek() == '\t') {
      return std::unexpected(
          Error{ErrorCode::UnexpectedTab, "unexpected tab in the middle of a line", line});
    }

    while (peek() == '\t' && cur_indent_stack_pointer < indent_stack_top) {
      cur_indent_stack_pointer += 1;
      current += 1;
    }

    start = current;
    int length = 0;

    if (peek() != '\t' && cur_indent_stack_pointer < indent_stack_top) {
      indent_stack_top -= 1;
      token.type = TokenType::Dedent;
      token.text = source.substr(start, length);
      return token;
    }

    bol = false;

    int max_indent_stack_size = indent_stack.size();

    switch (peek()) {
      // whitespace
      case '\t':
        if (indent_stack_top >= max_indent_stack_size) {
          return std::unexpected(
              Error{ErrorCode::TooManyIndents, "too many levels of indentation", line});
        }
        bol = true;
        token.type = TokenType::Indent;
        length = 1;
        current += 1;
        indent_stack[indent_stack_top] = 4;
        indent_stack_top += 1;
        cur_indent_stack_pointer += 1;
        break;
      case '\0':
        bol = true;
        token.type = TokenType::Eof;
        length = 0;
        break;
      case '\n':
        bol = true;
        token.type = TokenType::Newline;
        length = 1;
        current += 1;
        line += 1;
        cur_indent_stack_pointer = 0;
        break;
      // non-whitespace
      case '+':
        token.type = TokenType::Plus;
        length = 1;
        current += 1;
        break;
      case '-':
        token.type = TokenType::Minus;
        length = 1;
        current += 1;
        break;
      case '(':
        token.type = TokenType::LeftParen;
        length = 1;
        current += 1;
        break;
      case ')':
        token.type = TokenType::RightParen;
        length = 1;
        current += 1;
        break;
      case ':':
        token.type = TokenType::Colon;
        length = 1;
        current += 1;
        break;
      case '"':
        token.type = TokenType::String;
        length = 1;
        current += 1;
        while (peek() != '"') {
          if (peek() == '\0' || peek() == '\n') {
            return std::unexpected(
                Error{ErrorCode::UnclosedString, "string is missing a closing quote", line});
          }
          length += 1;
          current += 1;
        }

        // include closing "
        length += 1;
        current += 1;

        break;
      default:
        // collect the full length of the identifier
        length = 0;
        bool only_numbers = true;
        bool first_val_is_num = false;
        bool first_val_is_zero = false;

        if (peek() >= '0' && peek() <= '9') {
          first_val_is_num = true;
          if (peek() == '0') {
            first_val_is_zero = true;
          }
        }

        while (peek() != ' ' && peek() != '\n' && peek() != '(' && peek() != ')' && peek() != ':' &&
               peek() != '"' && peek() != '\t' && peek() != '\0' && peek() != '+' &&
               peek() != '-') {
          if (peek() < '0' || peek() > '9') {
            only_numbers = false;
          }
          current += 1;
          length += 1;
        }

        // check if def or identifier
        std::string_view def_str = "def";
        if (source.substr(start, length) == def_str) {
          token.type = TokenType::Def;
        } else if (only_numbers) {
          if (first_val_is_zero) {
            return std::unexpected(
                Error{ErrorCode::LeadingZero, "integer cannot start with 0", line});
          }
          token.type = TokenType::Integer;
        } else {
          if (first_val_is_num) {
            return std::unexpected(
                Error{ErrorCode::InvalidIdentifier, "identifier cannot start with a number", line});
          }
          token.type = TokenType::Identifier;
        }

        break;
    }

    token.text = source.substr(start, length);
    return token;
  }
};

}  // namespace snakelet
