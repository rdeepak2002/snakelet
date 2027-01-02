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
  Tokenizer tokenizer("def main():\n"
                      "\tprint(\"Hello world\")\n"
                      "\tprint(-1 + 29 - 103)\n"
                      "\n");
  validate_token(tokenizer.next(), TokenType::Def, "def", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "main", 1);
  validate_token(tokenizer.next(), TokenType::LeftParen, "(", 1);
  validate_token(tokenizer.next(), TokenType::RightParen, ")", 1);
  validate_token(tokenizer.next(), TokenType::Colon, ":", 1);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 1);

  validate_token(tokenizer.next(), TokenType::Indent, "\t", 2);
  validate_token(tokenizer.next(), TokenType::Identifier, "print", 2);
  validate_token(tokenizer.next(), TokenType::LeftParen, "(", 2);
  validate_token(tokenizer.next(), TokenType::String, "\"Hello world\"", 2);
  validate_token(tokenizer.next(), TokenType::RightParen, ")", 2);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 2);

  validate_token(tokenizer.next(), TokenType::Identifier, "print", 3);
  validate_token(tokenizer.next(), TokenType::LeftParen, "(", 3);
  validate_token(tokenizer.next(), TokenType::Minus, "-", 3);
  validate_token(tokenizer.next(), TokenType::Integer, "1", 3);
  validate_token(tokenizer.next(), TokenType::Plus, "+", 3);
  validate_token(tokenizer.next(), TokenType::Integer, "29", 3);
  validate_token(tokenizer.next(), TokenType::Minus, "-", 3);
  validate_token(tokenizer.next(), TokenType::Integer, "103", 3);
  validate_token(tokenizer.next(), TokenType::RightParen, ")", 3);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 3);

  validate_token(tokenizer.next(), TokenType::Newline, "\n", 4);
  validate_token(tokenizer.next(), TokenType::Dedent, "", 5);

  // end of file returns the same token if called repeatedly
  validate_token(tokenizer.next(), TokenType::Eof, "", 5);
  validate_token(tokenizer.next(), TokenType::Eof, "", 5);
  validate_token(tokenizer.next(), TokenType::Eof, "", 5);
}

TEST_CASE("multiplication") {
  Tokenizer tokenizer("2*x * 3");
  validate_token(tokenizer.next(), TokenType::Integer, "2", 1);
  validate_token(tokenizer.next(), TokenType::Star, "*", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "x", 1);
  validate_token(tokenizer.next(), TokenType::Star, "*", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "3", 1);
  validate_token(tokenizer.next(), TokenType::Eof, "", 1);
}

TEST_CASE("division") {
  Tokenizer tokenizer("6/x / 3");
  validate_token(tokenizer.next(), TokenType::Integer, "6", 1);
  validate_token(tokenizer.next(), TokenType::Slash, "/", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "x", 1);
  validate_token(tokenizer.next(), TokenType::Slash, "/", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "3", 1);
  validate_token(tokenizer.next(), TokenType::Eof, "", 1);
}

TEST_CASE("commas") {
  Tokenizer tokenizer("x(a,b, 1)");
  validate_token(tokenizer.next(), TokenType::Identifier, "x", 1);
  validate_token(tokenizer.next(), TokenType::LeftParen, "(", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "a", 1);
  validate_token(tokenizer.next(), TokenType::Comma, ",", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "b", 1);
  validate_token(tokenizer.next(), TokenType::Comma, ",", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "1", 1);
  validate_token(tokenizer.next(), TokenType::RightParen, ")", 1);
  validate_token(tokenizer.next(), TokenType::Eof, "", 1);
}

TEST_CASE("equals") {
  Tokenizer tokenizer("x = 5\ny=x");
  validate_token(tokenizer.next(), TokenType::Identifier, "x", 1);
  validate_token(tokenizer.next(), TokenType::Equal, "=", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "5", 1);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "y", 2);
  validate_token(tokenizer.next(), TokenType::Equal, "=", 2);
  validate_token(tokenizer.next(), TokenType::Identifier, "x", 2);
  validate_token(tokenizer.next(), TokenType::Eof, "", 2);
}

TEST_CASE("less than and greater than") {
  Tokenizer tokenizer("x < 5>y<1");
  validate_token(tokenizer.next(), TokenType::Identifier, "x", 1);
  validate_token(tokenizer.next(), TokenType::LessThan, "<", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "5", 1);
  validate_token(tokenizer.next(), TokenType::GreaterThan, ">", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "y", 1);
  validate_token(tokenizer.next(), TokenType::LessThan, "<", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "1", 1);
  validate_token(tokenizer.next(), TokenType::Eof, "", 1);
}

TEST_CASE("comparisons") {
  Tokenizer tokenizer("a == b<=c >= 1==2 = 3 != d!=4");
  validate_token(tokenizer.next(), TokenType::Identifier, "a", 1);
  validate_token(tokenizer.next(), TokenType::EqualEqual, "==", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "b", 1);
  validate_token(tokenizer.next(), TokenType::LessThanOrEqual, "<=", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "c", 1);
  validate_token(tokenizer.next(), TokenType::GreaterThanOrEqual, ">=", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "1", 1);
  validate_token(tokenizer.next(), TokenType::EqualEqual, "==", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "2", 1);
  validate_token(tokenizer.next(), TokenType::Equal, "=", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "3", 1);
  validate_token(tokenizer.next(), TokenType::NotEqual, "!=", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "d", 1);
  validate_token(tokenizer.next(), TokenType::NotEqual, "!=", 1);
  validate_token(tokenizer.next(), TokenType::Integer, "4", 1);
  validate_token(tokenizer.next(), TokenType::Eof, "", 1);
}

TEST_CASE("keywords") {
  Tokenizer tokenizer("return if elif else while for in and or not True False None iffy order");
  validate_token(tokenizer.next(), TokenType::Return, "return", 1);
  validate_token(tokenizer.next(), TokenType::If, "if", 1);
  validate_token(tokenizer.next(), TokenType::Elif, "elif", 1);
  validate_token(tokenizer.next(), TokenType::Else, "else", 1);
  validate_token(tokenizer.next(), TokenType::While, "while", 1);
  validate_token(tokenizer.next(), TokenType::For, "for", 1);
  validate_token(tokenizer.next(), TokenType::In, "in", 1);
  validate_token(tokenizer.next(), TokenType::And, "and", 1);
  validate_token(tokenizer.next(), TokenType::Or, "or", 1);
  validate_token(tokenizer.next(), TokenType::Not, "not", 1);
  validate_token(tokenizer.next(), TokenType::True, "True", 1);
  validate_token(tokenizer.next(), TokenType::False, "False", 1);
  validate_token(tokenizer.next(), TokenType::None, "None", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "iffy", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "order", 1);
  validate_token(tokenizer.next(), TokenType::Eof, "", 1);
}

TEST_CASE("blank lines do not end a block") {
  Tokenizer tokenizer("def f():\n"
                      "\ta\n"
                      "\n"
                      "\tb\n");
  validate_token(tokenizer.next(), TokenType::Def, "def", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "f", 1);
  validate_token(tokenizer.next(), TokenType::LeftParen, "(", 1);
  validate_token(tokenizer.next(), TokenType::RightParen, ")", 1);
  validate_token(tokenizer.next(), TokenType::Colon, ":", 1);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 1);
  validate_token(tokenizer.next(), TokenType::Indent, "\t", 2);
  validate_token(tokenizer.next(), TokenType::Identifier, "a", 2);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 2);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 3);
  validate_token(tokenizer.next(), TokenType::Identifier, "b", 4);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 4);
  validate_token(tokenizer.next(), TokenType::Dedent, "", 5);
  validate_token(tokenizer.next(), TokenType::Eof, "", 5);
}

TEST_CASE("end of file ends a block") {
  Tokenizer tokenizer("def f():\n"
                      "\ta");
  validate_token(tokenizer.next(), TokenType::Def, "def", 1);
  validate_token(tokenizer.next(), TokenType::Identifier, "f", 1);
  validate_token(tokenizer.next(), TokenType::LeftParen, "(", 1);
  validate_token(tokenizer.next(), TokenType::RightParen, ")", 1);
  validate_token(tokenizer.next(), TokenType::Colon, ":", 1);
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 1);
  validate_token(tokenizer.next(), TokenType::Indent, "\t", 2);
  validate_token(tokenizer.next(), TokenType::Identifier, "a", 2);
  validate_token(tokenizer.next(), TokenType::Dedent, "", 2);
  validate_token(tokenizer.next(), TokenType::Eof, "", 2);
}

TEST_CASE("zero by itself is an integer") {
  Tokenizer tokenizer("0");
  validate_token(tokenizer.next(), TokenType::Integer, "0", 1);
  validate_token(tokenizer.next(), TokenType::Eof, "", 1);
}

TEST_CASE("floats") {
  Tokenizer tokenizer("1.5 0.25");
  validate_token(tokenizer.next(), TokenType::Float, "1.5", 1);
  validate_token(tokenizer.next(), TokenType::Float, "0.25", 1);
  validate_token(tokenizer.next(), TokenType::Eof, "", 1);
}

// invalid source gives an error instead of crashing
TEST_CASE("string is missing a closing quote") {
  Tokenizer tokenizer("\n\"hello");
  validate_token(tokenizer.next(), TokenType::Newline, "\n", 1);
  auto result = tokenizer.next();
  REQUIRE(!result.has_value());
  CHECK(result.error().code == ErrorCode::UnclosedString);
  CHECK(result.error().line == 2);
}
