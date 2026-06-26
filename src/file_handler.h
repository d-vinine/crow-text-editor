#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stdio.h>

typedef struct {
  FILE *fp;
  size_t fsize;
} file_ctx_t;

int file_open(file_ctx_t *f_ctx, const char *path);
int file_read(const file_ctx_t *f_ctx, char *buff);
int file_write(const file_ctx_t *f_ctx, const char *buff, size_t size);
void file_cleanup(const file_ctx_t *f_ctx);

#endif 
