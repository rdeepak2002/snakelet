#include <catch2/catch_test_macros.hpp>

import std;
import error;
import tokenizer;

using namespace snakelet;

void validate_token(const std::expected<Token, Error> &actual, TokenType expected_type,
                    std::string_view expected_text, int expected_line) {
  CAPTURE(expected_text, expected_line);
  REQUIRE(actual.has_value());
  CHECK(actual->type == expected_type);
  CHECK(actual->text == expected_text);
  CHECK(actual->line == expected_line);
}

TEST_CASE("tokenizes a program") {
  Tokenizer tokenizer("def main():\n\tprint(\"Hello world\")\n\tprint(-1 + 29 - 103)\n\n");
  validate_token(tokenizer.scan(), TokenType::Def, "def", 1);
  validate_token(tokenizer.scan(), TokenType::Identifier, "main", 1);
  validate_token(tokenizer.scan(), TokenType::LeftParen, "(", 1);
  validate_token(tokenizer.scan(), TokenType::RightParen, ")", 1);
  validate_token(tokenizer.scan(), TokenType::Colon, ":", 1);
  validate_token(tokenizer.scan(), TokenType::Newline, "\n", 1);

  validate_token(tokenizer.scan(), TokenType::Indent, "\t", 2);
  validate_token(tokenizer.scan(), TokenType::Identifier, "print", 2);
  validate_token(tokenizer.scan(), TokenType::LeftParen, "(", 2);
  validate_token(tokenizer.scan(), TokenType::String, "\"Hello world\"", 2);
  validate_token(tokenizer.scan(), TokenType::RightParen, ")", 2);
  validate_token(tokenizer.scan(), TokenType::Newline, "\n", 2);

  validate_token(tokenizer.scan(), TokenType::Identifier, "print", 3);
  validate_token(tokenizer.scan(), TokenType::LeftParen, "(", 3);
  validate_token(tokenizer.scan(), TokenType::Minus, "-", 3);
  validate_token(tokenizer.scan(), TokenType::Integer, "1", 3);
  validate_token(tokenizer.scan(), TokenType::Plus, "+", 3);
  validate_token(tokenizer.scan(), TokenType::Integer, "29", 3);
  validate_token(tokenizer.scan(), TokenType::Minus, "-", 3);
  validate_token(tokenizer.scan(), TokenType::Integer, "103", 3);
  validate_token(tokenizer.scan(), TokenType::RightParen, ")", 3);
  validate_token(tokenizer.scan(), TokenType::Newline, "\n", 3);

  validate_token(tokenizer.scan(), TokenType::Dedent, "", 4);
  validate_token(tokenizer.scan(), TokenType::Newline, "\n", 4);

  // end of file returns the same token if called repeatedly
  validate_token(tokenizer.scan(), TokenType::Eof, "", 5);
  validate_token(tokenizer.scan(), TokenType::Eof, "", 5);
  validate_token(tokenizer.scan(), TokenType::Eof, "", 5);
}

// invalid source gives an error instead of crashing
TEST_CASE("string is missing a closing quote") {
  Tokenizer tokenizer("\n\"hello");
  validate_token(tokenizer.scan(), TokenType::Newline, "\n", 1);
  auto result = tokenizer.scan();
  REQUIRE(!result.has_value());
  CHECK(result.error().code == ErrorCode::UnclosedString);
  CHECK(result.error().line == 2);
}
