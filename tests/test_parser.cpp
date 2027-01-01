#include <catch2/catch_test_macros.hpp>

import std;
import error;
import parser;

using namespace snakelet;

TEST_CASE("parses an integer") {
  Parser parser("12");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  CHECK(std::get<NodeInteger>(program.blocks[0]->as).value == 12);
}

TEST_CASE("integers can be up to 64 bits") {
  Parser largest("9223372036854775807");
  auto root = largest.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  CHECK(std::get<NodeInteger>(program.blocks[0]->as).value == 9223372036854775807);

  Parser too_large("9223372036854775808");
  auto error = too_large.parse();
  REQUIRE(!error.has_value());
  CHECK(error.error().code == ErrorCode::IntegerTooLarge);
}

TEST_CASE("parses a float") {
  Parser parser("1.5");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  CHECK(std::get<NodeFloat>(program.blocks[0]->as).value == 1.5);
}

TEST_CASE("parses a string") {
  Parser parser("\"hello\"");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  CHECK(std::get<NodeString>(program.blocks[0]->as).value == "hello");
}

TEST_CASE("parses a negative integer") {
  Parser parser("-321");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &child = std::get<NodeNegate>(program.blocks[0]->as).child;
  CHECK(std::get<NodeInteger>(child->as).value == 321);
}

TEST_CASE("parses addition") {
  Parser parser("1 + 2 + 3");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &add = std::get<NodeAdd>(program.blocks[0]->as);
  auto &left = std::get<NodeAdd>(add.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 1);
  CHECK(std::get<NodeInteger>(left.right->as).value == 2);
  CHECK(std::get<NodeInteger>(add.right->as).value == 3);
}

TEST_CASE("parses subtraction") {
  Parser parser("1 + 2 - 3");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &subtract = std::get<NodeMinus>(program.blocks[0]->as);
  auto &left = std::get<NodeAdd>(subtract.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 1);
  CHECK(std::get<NodeInteger>(left.right->as).value == 2);
  CHECK(std::get<NodeInteger>(subtract.right->as).value == 3);
}

TEST_CASE("parses parentheses") {
  Parser parser("1 - (2 + 3)");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &minus = std::get<NodeMinus>(program.blocks[0]->as);
  auto &right = std::get<NodeAdd>(minus.right->as);
  CHECK(std::get<NodeInteger>(minus.left->as).value == 1);
  CHECK(std::get<NodeInteger>(right.left->as).value == 2);
  CHECK(std::get<NodeInteger>(right.right->as).value == 3);
}

TEST_CASE("parses multiplication") {
  Parser parser("1 + 2 * 3");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &add = std::get<NodeAdd>(program.blocks[0]->as);
  auto &right = std::get<NodeMultiply>(add.right->as);
  CHECK(std::get<NodeInteger>(add.left->as).value == 1);
  CHECK(std::get<NodeInteger>(right.left->as).value == 2);
  CHECK(std::get<NodeInteger>(right.right->as).value == 3);
}

TEST_CASE("parses multiplication at the start") {
  Parser parser("2 * 3 + 4");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &add = std::get<NodeAdd>(program.blocks[0]->as);
  auto &left = std::get<NodeMultiply>(add.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 2);
  CHECK(std::get<NodeInteger>(left.right->as).value == 3);
  CHECK(std::get<NodeInteger>(add.right->as).value == 4);
}

TEST_CASE("parses division") {
  Parser parser("8 / 4 * 2");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &multiply = std::get<NodeMultiply>(program.blocks[0]->as);
  auto &left = std::get<NodeDivide>(multiply.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 8);
  CHECK(std::get<NodeInteger>(left.right->as).value == 4);
  CHECK(std::get<NodeInteger>(multiply.right->as).value == 2);
}

TEST_CASE("parses an identifier") {
  Parser parser("4 * (x + y) + 5");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &add = std::get<NodeAdd>(program.blocks[0]->as);
  auto &left = std::get<NodeMultiply>(add.left->as);
  CHECK(std::get<NodeInteger>(left.left->as).value == 4);
  auto &inner = std::get<NodeAdd>(left.right->as);
  CHECK(std::get<NodeIdentifier>(inner.left->as).name == "x");
  CHECK(std::get<NodeIdentifier>(inner.right->as).name == "y");
  CHECK(std::get<NodeInteger>(add.right->as).value == 5);
}

TEST_CASE("parses a call") {
  Parser parser("print(1 + 2)");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &call = std::get<NodeFunctionCall>(program.blocks[0]->as);
  CHECK(call.name == "print");
  REQUIRE(call.args.size() == 1);
  auto &argument = std::get<NodeAdd>(call.args[0]->as);
  CHECK(std::get<NodeInteger>(argument.left->as).value == 1);
  CHECK(std::get<NodeInteger>(argument.right->as).value == 2);
}

TEST_CASE("parses a call with no arguments") {
  Parser parser("print()");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &call = std::get<NodeFunctionCall>(program.blocks[0]->as);
  CHECK(call.name == "print");
  CHECK(call.args.empty());
}

TEST_CASE("parses addition after a call") {
  Parser parser("print(1) + 2");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  REQUIRE(std::holds_alternative<NodeAdd>(program.blocks[0]->as));
  auto &add = std::get<NodeAdd>(program.blocks[0]->as);
  CHECK(std::get<NodeFunctionCall>(add.left->as).name == "print");
  CHECK(std::get<NodeInteger>(add.right->as).value == 2);
}

TEST_CASE("parses a call inside a call") {
  Parser parser("print(print(1), 2)");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  auto &call = std::get<NodeFunctionCall>(program.blocks[0]->as);
  REQUIRE(call.args.size() == 2);
  auto &inner = std::get<NodeFunctionCall>(call.args[0]->as);
  REQUIRE(inner.args.size() == 1);
  CHECK(std::get<NodeInteger>(inner.args[0]->as).value == 1);
  CHECK(std::get<NodeInteger>(call.args[1]->as).value == 2);
}

TEST_CASE("arguments need a comma between them") {
  Parser parser("f(1 2)");
  auto root = parser.parse();
  REQUIRE(!root.has_value());
  CHECK(root.error().code == ErrorCode::UnexpectedToken);
}

TEST_CASE("parses a program with two lines") {
  Parser parser("print(1)\n"
                "print(2)\n");
  auto root = parser.parse();
  REQUIRE(root.has_value());
  auto &program = std::get<NodeProgram>((*root)->as);
  REQUIRE(program.blocks.size() == 2);
  auto &first = std::get<NodeFunctionCall>(program.blocks[0]->as);
  CHECK(std::get<NodeInteger>(first.args[0]->as).value == 1);
  auto &second = std::get<NodeFunctionCall>(program.blocks[1]->as);
  CHECK(std::get<NodeInteger>(second.args[0]->as).value == 2);
}

TEST_CASE("errors from the tokenizer propagate to the parser") {
  Parser parser("\"hello");
  auto root = parser.parse();
  REQUIRE(!root.has_value());
  CHECK(root.error().code == ErrorCode::UnclosedString);
  CHECK(root.error().message == "string is missing a closing quote");
}
