
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "../src/parser.h"

int main() {
	unsigned char buffer[1024];
	Arena arena;
	arena_init(&arena, buffer, sizeof(buffer));
	Allocator allocator = arena_allocator(&arena);

	Parser parser;

	char *source = "12";
  init_parser(&parser, allocator, source);
  Node *root = parse(&parser);
  assert(root != NULL);
  assert(parser.error.code == ERROR_NONE);
  assert(root->type == NODE_INTEGER);
  assert(root->as.integer.value == 12);

	source = "-321";
  init_parser(&parser, allocator, source);
  root = parse(&parser);
  assert(root != NULL);
  assert(parser.error.code == ERROR_NONE);
  assert(root->type == NODE_NEGATE);
  assert(root->as.negate.child->type == NODE_INTEGER);
  assert(root->as.negate.child->as.integer.value == 321);

	source = "def main():\n\tprint(\"Hello world\")\n\tprint(-1 + 29 - 103)\n\n";
  init_parser(&parser, allocator, source);
  root = parse(&parser);
  assert(root == NULL);
  assert(parser.error.code == ERROR_SYNTAX);
  assert(parser.error.line == 0);

  // errors from the tokenizer propagate to the parser
  init_parser(&parser, allocator, "\"hello");
  assert(parse(&parser) == NULL);
  assert(parser.error.code == ERROR_SYNTAX);
  assert(strcmp(parser.error.message, "string is missing a closing quote") == 0);

  // arena too small for a node
  Arena small_arena;
  arena_init(&small_arena, buffer, 1);
  init_parser(&parser, arena_allocator(&small_arena), "12");
  assert(parse(&parser) == NULL);
  assert(parser.error.code == ERROR_OUT_OF_MEMORY);

	return 0;
}
