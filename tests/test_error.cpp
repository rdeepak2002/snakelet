#include <catch2/catch_test_macros.hpp>

import std;
import error;
import tokenizer;
import parser;

using namespace snakelet;

TEST_CASE("error has a code, message and line") {
  Error error{ErrorCode::UnclosedString, "string is missing a closing quote", 3};
  CHECK(error.code == ErrorCode::UnclosedString);
  CHECK(error.message == "string is missing a closing quote");
  CHECK(error.line == 3);
}

TEST_CASE("each mistake gives its own error code") {
  std::vector<std::pair<std::string, ErrorCode>> mistakes = {
      {"-\t5", ErrorCode::UnexpectedTab},     {"\"hello", ErrorCode::UnclosedString},
      {"012", ErrorCode::LeadingZero},        {"1.2.3", ErrorCode::TooManyDots},
      {"1abc", ErrorCode::InvalidIdentifier}, {"!x", ErrorCode::UnexpectedCharacter},
  };

  for (auto &[source, code] : mistakes) {
    CAPTURE(source);
    Parser parser(source);
    auto root = parser.parse();
    REQUIRE(!root.has_value());
    CHECK(root.error().code == code);
  }
}

TEST_CASE("too many levels of indentation") {
  std::string source(257, '\t');
  Tokenizer tokenizer(source);
  for (int i = 0; i < 256; ++i) {
    REQUIRE(tokenizer.next().has_value());
  }

  auto result = tokenizer.next();
  REQUIRE(!result.has_value());
  CHECK(result.error().code == ErrorCode::TooManyIndents);
}
