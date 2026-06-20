#ifndef __GAP_BUFFER_H__
#define __GAP_BUFFER_H__

#include <stdlib.h>

typedef struct {
  char *buff;
  size_t buff_size;

  size_t gap_start;
  size_t gap_size;

  size_t text_size;
} gap_buffer_t;
int gb_init(gap_buffer_t *gb, size_t text_size, size_t gap_size);
void gb_mv_right(gap_buffer_t *gb);
void gb_mv_left(gap_buffer_t *gb);
int gb_insert(gap_buffer_t *gb, char c);
char gb_delete(gap_buffer_t *gb);
size_t gb_get_eol(gap_buffer_t *gb, size_t row);
size_t gb_get_last_line(gap_buffer_t *gb);
void gb_gap_goto(gap_buffer_t *gb, size_t c_row, size_t c_col);
void gb_clean(gap_buffer_t *gb);

#endif
