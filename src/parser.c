#include <string.h>
#include <assert.h>
#include "parser.h"

void init_parser(Parser *parser, Allocator allocator, const char *source) {
  parser->allocator = allocator;
  init_tokenizer(&parser->tokenizer, source);
}

Node *parse(Parser *parser) {
  return NULL;
}
