#include "file_handler.h"

#include <unistd.h>

int file_open(file_ctx_t *f_ctx, const char *path) {
  f_ctx->fp = fopen(path, "r+");
  if (!f_ctx->fp) {
    return -1;
  }

  long pos;
  if (fseek(f_ctx->fp, 0, SEEK_END) < 0 || (pos = ftell(f_ctx->fp)) < 0) {
    fclose(f_ctx->fp);
    return -1;
  }

  f_ctx->fsize = pos;
  rewind(f_ctx->fp);

  return 0;
}

int file_read(const file_ctx_t *f_ctx, char *buff) {
  if (fread(buff, 1, f_ctx->fsize, f_ctx->fp) < f_ctx->fsize) {
    if (ferror(f_ctx->fp))
      return -1;
  }

  return 0;
}

int file_write(const file_ctx_t *f_ctx, const char *buff, size_t size) {
  rewind(f_ctx->fp);

  ftruncate(fileno(f_ctx->fp), 0);

  if (fwrite(buff, 1, size, f_ctx->fp) < size)
    return -1;

  return 0;
}

void file_cleanup(const file_ctx_t *f_ctx) { fclose(f_ctx->fp); }
