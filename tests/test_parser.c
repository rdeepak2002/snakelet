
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
  assert(root->type == NODE_INTEGER);
  assert(root->as.integer.value == 12);

	source = "def main():\n\tprint(\"Hello world\")\n\tprint(-1 + 29 - 103)\n\n";
  init_parser(&parser, allocator, source);
  root = parse(&parser);
  assert(root == NULL);

	return 0;
}
