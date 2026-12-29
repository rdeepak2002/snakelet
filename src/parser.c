#include <string.h>
#include <assert.h>
#include "parser.h"

void init_parser(Parser *parser, Allocator allocator, const char *source) {
  parser->allocator = allocator;
  init_tokenizer(&parser->tokenizer, source);
}

Node *parse(Parser *parser) {
  Token token = scan_token(&parser->tokenizer);
  if (token.type == TOKEN_INTEGER) {
    Allocator allocator = parser->allocator;
    Node *node = allocator.calloc(allocator.user_data, sizeof(Node));
    if (node == NULL) {
      // todo: improve error handling
      return NULL;
    }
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
  return NULL;
}
