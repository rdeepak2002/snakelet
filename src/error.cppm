export module error;

import std;

export namespace snakelet {

enum class ErrorCode {
  UnexpectedTab,
  TooManyIndents,
  UnclosedString,
  LeadingZero,
  InvalidIdentifier,
  UnexpectedToken
};

struct Error {
  ErrorCode code;
  std::string_view message;
  int line;
};

}  // namespace snakelet
