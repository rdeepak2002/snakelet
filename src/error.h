#ifndef SNAKELET_ERROR_H
#define SNAKELET_ERROR_H

#include <stddef.h>

typedef enum ErrorCode {
  ERROR_NONE,
  ERROR_OUT_OF_MEMORY,
  ERROR_SYNTAX
} ErrorCode;

typedef struct Error {
  ErrorCode code;
  const char *message;
  int line;
} Error;

#endif // SNAKELET_ERROR_H
