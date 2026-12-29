
#ifndef SNAKELET_PARSER_H
#define SNAKELET_PARSER_H

#include <stddef.h>
#include "allocator.h"
#include "error.h"
#include "tokenizer.h"

typedef struct Parser {
  Allocator allocator;
  Tokenizer tokenizer;
  Error error;
} Parser;

typedef enum NodeType {
  NODE_FUNCTION,
  NODE_INTEGER,
  NODE_NEGATE
} NodeType;

typedef struct NodeFunction {
  const char *name;
  int name_length;
} NodeFunction;

typedef struct NodeNegate {
  struct Node* child;
} NodeNegate;

typedef struct NodeInteger {
  int value;
} NodeInteger;

typedef struct Node {
  NodeType type;
  union {
    NodeFunction function;
    NodeInteger integer;
    NodeNegate negate;
  } as;
} Node;

void init_parser(Parser *parser, Allocator allocator, const char *source);

// returns NULL on failure, with the reason in parser->error
Node *parse(Parser *parser);

#endif // SNAKELET_PARSER_H
