#include <catch2/catch_test_macros.hpp>

import std;
import error;
import parser;

using namespace snakelet;

TEST_CASE("parses an integer") {
  Parser parser("12");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  CHECK(std::get<NodeInteger>((*root)->as).value == 12);
}

TEST_CASE("parses a float") {
  Parser parser("1.5");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  CHECK(std::get<NodeFloat>((*root)->as).value == 1.5);
}

TEST_CASE("parses a string") {
  Parser parser("\"hello\"");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  CHECK(std::get<NodeString>((*root)->as).value == "hello");
}

TEST_CASE("parses a negative integer") {
  Parser parser("-321");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &child = std::get<NodeNegate>((*root)->as).child;
  CHECK(std::get<NodeInteger>(child->as).value == 321);
}

TEST_CASE("parses addition") {
  Parser parser("1 + 2 + 3");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &add = std::get<NodeAdd>((*root)->as);
  auto &left = std::get<NodeAdd>(add.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 1);
  CHECK(std::get<NodeInteger>(left.right->as).value == 2);
  CHECK(std::get<NodeInteger>(add.right->as).value == 3);
}

TEST_CASE("parses subtraction") {
  Parser parser("1 + 2 - 3");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &subtract = std::get<NodeMinus>((*root)->as);
  auto &left = std::get<NodeAdd>(subtract.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 1);
  CHECK(std::get<NodeInteger>(left.right->as).value == 2);
  CHECK(std::get<NodeInteger>(subtract.right->as).value == 3);
}

TEST_CASE("parses parentheses") {
  Parser parser("1 - (2 + 3)");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &minus = std::get<NodeMinus>((*root)->as);
  auto &right = std::get<NodeAdd>(minus.right->as);
  CHECK(std::get<NodeInteger>(minus.left->as).value == 1);
  CHECK(std::get<NodeInteger>(right.left->as).value == 2);
  CHECK(std::get<NodeInteger>(right.right->as).value == 3);
}

TEST_CASE("parses multiplication") {
  Parser parser("1 + 2 * 3");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &add = std::get<NodeAdd>((*root)->as);
  auto &right = std::get<NodeMultiply>(add.right->as);
  CHECK(std::get<NodeInteger>(add.left->as).value == 1);
  CHECK(std::get<NodeInteger>(right.left->as).value == 2);
  CHECK(std::get<NodeInteger>(right.right->as).value == 3);
}

TEST_CASE("parses multiplication at the start") {
  Parser parser("2 * 3 + 4");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &add = std::get<NodeAdd>((*root)->as);
  auto &left = std::get<NodeMultiply>(add.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 2);
  CHECK(std::get<NodeInteger>(left.right->as).value == 3);
  CHECK(std::get<NodeInteger>(add.right->as).value == 4);
}

TEST_CASE("parses division") {
  Parser parser("8 / 4 * 2");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &multiply = std::get<NodeMultiply>((*root)->as);
  auto &left = std::get<NodeDivide>(multiply.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 8);
  CHECK(std::get<NodeInteger>(left.right->as).value == 4);
  CHECK(std::get<NodeInteger>(multiply.right->as).value == 2);
}

TEST_CASE("parses an identifier") {
  Parser parser("4 * (x + y) + 5");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &add = std::get<NodeAdd>((*root)->as);
  auto &left = std::get<NodeMultiply>(add.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 4);
  auto &inner = std::get<NodeAdd>(left.right->as);
  CHECK(std::get<NodeIdentifier>(inner.left->as).name == "x");
  CHECK(std::get<NodeIdentifier>(inner.right->as).name == "y");
  CHECK(std::get<NodeInteger>(add.right->as).value == 5);
}

TEST_CASE("errors from the tokenizer propagate to the parser") {
  Parser parser("\"hello");
  auto root = parser.parse();
  REQUIRE(!root.has_value());
  CHECK(root.error().code == ErrorCode::UnclosedString);
  CHECK(root.error().message == "string is missing a closing quote");
}
