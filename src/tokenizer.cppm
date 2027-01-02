export module tokenizer;

import std;
import error;

export namespace snakelet {

enum class TokenType {
  Def,                 // 'def' part of defining a function
  Return,              // ex: return
  If,                  // ex: if
  Elif,                // ex: elif
  Else,                // ex: else
  While,               // ex: while
  For,                 // ex: for
  In,                  // ex: in
  And,                 // ex: and
  Or,                  // ex: or
  Not,                 // ex: not
  True,                // ex: True
  False,               // ex: False
  None,                // ex: None
  Identifier,          // ex: print, main, x, foo, bar, etc. (cannot start with num)
  LeftParen,           // ex: (
  RightParen,          // ex: )
  Colon,               // ex: :
  Comma,               // ex: ,
  String,              // ex: "Hello World"
  Integer,             // ex: 123
  Float,               // ex: 1.5
  Plus,                // ex: +
  Minus,               // ex: -
  Star,                // ex: *
  Slash,               // ex: /
  Equal,               // ex: =
  LessThan,            // ex: <
  GreaterThan,         // ex: >
  EqualEqual,          // ex: ==
  NotEqual,            // ex: !=
  LessThanOrEqual,     // ex: <=
  GreaterThanOrEqual,  // ex: >=
  Newline,             // new line
  Indent,              // indentation
  Dedent,              // undoing indentation
  Eof                  // end of file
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

  char peek_character() const {
    return current < source.size() ? source[current] : '\0';
  }
public:
  explicit Tokenizer(std::string_view source) : source(source) {}

  std::expected<Token, Error> peek() const {
    Tokenizer copy = *this;
    return copy.next();
  }

  std::expected<Token, Error> next() {
    Token token;
    token.line = line;

    // ignore white space
    while (peek_character() == ' ') {
      current += 1;
    }

    // no tabs in middle of line
    if (!bol && peek_character() == '\t') {
      return std::unexpected(
          Error{ErrorCode::UnexpectedTab, "unexpected tab in the middle of a line", line});
    }

    while (peek_character() == '\t' && cur_indent_stack_pointer < indent_stack_top) {
      cur_indent_stack_pointer += 1;
      current += 1;
    }

    start = current;
    int length = 0;

    if (peek_character() == '\0') {
      cur_indent_stack_pointer = 0;
    }

    if (peek_character() != '\t' && peek_character() != '\n' &&
        cur_indent_stack_pointer < indent_stack_top) {
      indent_stack_top -= 1;
      token.type = TokenType::Dedent;
      token.text = source.substr(start, length);
      return token;
    }

    bol = false;

    int max_indent_stack_size = indent_stack.size();

    switch (peek_character()) {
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
      case '*':
        token.type = TokenType::Star;
        length = 1;
        current += 1;
        break;
      case '/':
        token.type = TokenType::Slash;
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
      case ',':
        token.type = TokenType::Comma;
        length = 1;
        current += 1;
        break;
      case '=':
        token.type = TokenType::Equal;
        length = 1;
        current += 1;
        if (peek_character() == '=') {
          token.type = TokenType::EqualEqual;
          length = 2;
          current += 1;
        }
        break;
      case '!':
        current += 1;
        if (peek_character() != '=') {
          return std::unexpected(
              Error{ErrorCode::UnexpectedCharacter, "unexpected !, use != or not", line});
        }
        token.type = TokenType::NotEqual;
        length = 2;
        current += 1;
        break;
      case '<':
        token.type = TokenType::LessThan;
        length = 1;
        current += 1;
        if (peek_character() == '=') {
          token.type = TokenType::LessThanOrEqual;
          length = 2;
          current += 1;
        }
        break;
      case '>':
        token.type = TokenType::GreaterThan;
        length = 1;
        current += 1;
        if (peek_character() == '=') {
          token.type = TokenType::GreaterThanOrEqual;
          length = 2;
          current += 1;
        }
        break;
      case '"':
        token.type = TokenType::String;
        length = 1;
        current += 1;
        while (peek_character() != '"') {
          if (peek_character() == '\0' || peek_character() == '\n') {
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
        bool seen_dot = false;

        if (peek_character() >= '0' && peek_character() <= '9') {
          first_val_is_num = true;
          if (peek_character() == '0') {
            first_val_is_zero = true;
          }
        }

        while (peek_character() != ' ' && peek_character() != '\n' && peek_character() != '(' &&
               peek_character() != ')' && peek_character() != ':' && peek_character() != '"' &&
               peek_character() != '\t' && peek_character() != '\0' && peek_character() != '+' &&
               peek_character() != '-' && peek_character() != '*' && peek_character() != '/' &&
               peek_character() != ',' && peek_character() != '=' && peek_character() != '<' &&
               peek_character() != '>' && peek_character() != '!') {
          if (first_val_is_num && peek_character() == '.') {
            if (seen_dot) {
              return std::unexpected(
                  Error{ErrorCode::TooManyDots, "number cannot have more than one dot", line});
            }
            seen_dot = true;
          } else if (peek_character() < '0' || peek_character() > '9') {
            only_numbers = false;
          }
          current += 1;
          length += 1;
        }

        // check if keyword or identifier
        std::string_view word = source.substr(start, length);
        if (word == "def") {
          token.type = TokenType::Def;
        } else if (word == "return") {
          token.type = TokenType::Return;
        } else if (word == "if") {
          token.type = TokenType::If;
        } else if (word == "elif") {
          token.type = TokenType::Elif;
        } else if (word == "else") {
          token.type = TokenType::Else;
        } else if (word == "while") {
          token.type = TokenType::While;
        } else if (word == "for") {
          token.type = TokenType::For;
        } else if (word == "in") {
          token.type = TokenType::In;
        } else if (word == "and") {
          token.type = TokenType::And;
        } else if (word == "or") {
          token.type = TokenType::Or;
        } else if (word == "not") {
          token.type = TokenType::Not;
        } else if (word == "True") {
          token.type = TokenType::True;
        } else if (word == "False") {
          token.type = TokenType::False;
        } else if (word == "None") {
          token.type = TokenType::None;
        } else if (only_numbers) {
          if (first_val_is_zero && length > 1 && !seen_dot) {
            return std::unexpected(
                Error{ErrorCode::LeadingZero, "integer cannot start with 0", line});
          }
          token.type = seen_dot ? TokenType::Float : TokenType::Integer;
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
