#include <string.h>
#include <assert.h>
#include "parser.h"

void init_parser(Parser *parser, Allocator allocator, const char *source) {
  parser->allocator = allocator;
  init_tokenizer(&parser->tokenizer, source);
  parser->error = (Error) { .code = ERROR_NONE };
}

Node *parse(Parser *parser) {
  Token token = scan_token(&parser->tokenizer);
  Allocator allocator = parser->allocator;

  if (token.type == TOKEN_ERROR) {
    parser->error = parser->tokenizer.error;
    return NULL;
  }

  Node *node = allocator.calloc(allocator.user_data, sizeof(Node));
  if (node == NULL) {
    parser->error = (Error) { ERROR_OUT_OF_MEMORY, "out of memory", token.line };
    return NULL;
  }

  if (token.type == TOKEN_MINUS) {
    node->type = NODE_NEGATE;
    node->as.negate = (NodeNegate) {
      .child = parse(parser) 
    };
    return node;
  }

  if (token.type == TOKEN_INTEGER) {
    node->type = NODE_INTEGER;
    int value = 0;
    for (int i = 0; i < token.length; ++i) {
      value = value * 10 + (token.start[i] - '0');
    }
    node->as.integer = (NodeInteger) { 
      .value = value
    };
    return node;
  }

  parser->error = (Error) { ERROR_SYNTAX, "unexpected token", token.line };
  return NULL;
}
