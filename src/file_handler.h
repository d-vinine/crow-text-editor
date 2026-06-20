#ifndef __FILE_HANDLER_H__
#define __FILE_HANDLER_H__

#include <stdio.h>

typedef struct {
  FILE *fp;
  size_t fsize;

  const char rel_path[1024]; // path rel to working dir
} file_ctx_t;

int file_open(file_ctx_t *f_ctx, const char *path);
int file_read(const file_ctx_t *f_ctx, char *buff);
int file_write(const file_ctx_t *f_ctx, const char *buff, size_t size);
void file_cleanup(const file_ctx_t *f_ctx);

#endif // !__FILE_HANDLER_H__
