
#ifndef SNAKELET_PARSER_H
#define SNAKELET_PARSER_H

#include <stddef.h>
#include "allocator.h"
#include "tokenizer.h"

typedef struct Parser {
  Allocator allocator;
  Tokenizer tokenizer;
} Parser;

typedef enum NodeType {
  NODE_FUNCTION,
  NODE_INTEGER
} NodeType;

typedef struct NodeFunction {
  const char *name;
  int name_length;
} NodeFunction;

typedef struct NodeInteger {
  int value;
} NodeInteger;

typedef struct Node {
  NodeType type;
  union {
    NodeFunction function;
    NodeInteger integer;
  } as;
} Node;

void init_parser(Parser *parser, Allocator allocator, const char *source);

Node *parse(Parser *parser);

#endif // SNAKELET_PARSER_H
