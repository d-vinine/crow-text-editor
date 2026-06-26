#include "gap_buffer.h"
#include <stdio.h>

static char gb_char_at(gap_buffer_t *gb, size_t pos) {
  return (pos < gb->gap_start) ? gb->buff[pos] : gb->buff[pos + gb->gap_size];
}

int gb_init(gap_buffer_t *gb, size_t text_size, size_t gap_size) {
  gb->buff_size = text_size + gap_size;

  gb->buff = malloc(gb->buff_size);
  if (!gb->buff) {
    return -1;
  }

  gb->gap_start = 0;
  gb->gap_size = gap_size;

  gb->text_size = text_size;

  return 0;
}

void gb_mv_right(gap_buffer_t *gb) {
  if (gb->gap_start < gb->text_size) {
    gb->buff[gb->gap_start] = gb->buff[gb->gap_start + gb->gap_size];
    gb->gap_start++;
  }
}

void gb_mv_left(gap_buffer_t *gb) {
  if (gb->gap_start > 0) {
    gb->buff[gb->gap_start + gb->gap_size - 1] = gb->buff[gb->gap_start - 1];
    gb->gap_start--;
  }
}

int gb_insert(gap_buffer_t *gb, char c) {
  if (gb->gap_size == 1) {
    gb->buff_size *= 2;

    char *new_buff = malloc(gb->buff_size);
    if (!new_buff) {
      return -1;
    }

    size_t old_gap_size = gb->gap_size;
    gb->gap_size = gb->buff_size - gb->text_size;

    for (size_t i = 0; i < gb->gap_start; i++) {
      new_buff[i] = gb->buff[i];
    }
    for (size_t i = 0; i < gb->text_size - gb->gap_start; i++) {
      new_buff[gb->gap_start + gb->gap_size + i] =
          gb->buff[gb->gap_start + old_gap_size + i];
    }

    free(gb->buff);
    gb->buff = new_buff;
  }

  gb->buff[gb->gap_start] = c;
  gb->text_size++;
  gb->gap_start++;
  gb->gap_size--;

  return 0;
}

void gb_gap_goto(gap_buffer_t *gb, size_t c_row, size_t c_col) {
  size_t line = 0;
  size_t col = 0;

  size_t off = 0;
  for (size_t pos = 0; pos < gb->text_size; pos++) {
    char ch = gb_char_at(gb, pos);

    if (line == c_row && col == c_col)
      break;

    if (ch == '\n') {
      line++;
      col = 0;
    } else {
      col++;
    }
    off++;
  }

  while (gb->gap_start < off) {
    gb->buff[gb->gap_start] = gb->buff[gb->gap_start + gb->gap_size];
    gb->gap_start++;
  }

  while (gb->gap_start > off) {
    gb->buff[gb->gap_start + gb->gap_size - 1] = gb->buff[gb->gap_start - 1];
    gb->gap_start--;
  }
}

size_t gb_get_eol(gap_buffer_t *gb, size_t row) {
  size_t line = 0;
  size_t col = 0;

  for (size_t pos = 0; pos < gb->text_size; pos++) {
    char ch = gb_char_at(gb, pos);

    if (line == row && ch == '\n')
      return col;

    if (ch == '\n') {
      line++;
      col = 0;
    } else {
      col++;
    }
  }

  return col;
}

size_t gb_get_last_line(gap_buffer_t *gb) {
  size_t lines = 0;

  for (size_t pos = 0; pos < gb->text_size; pos++) {
    if (gb_char_at(gb, pos) == '\n')
      lines++;
  }

  return lines;
}

char gb_delete(gap_buffer_t *gb) {
  if (gb->gap_start > 0) {
    gb->gap_start--;
    gb->gap_size++;
    gb->text_size--;
  }

  return gb->buff[gb->gap_start];
}

void gb_clean(gap_buffer_t *gb) { free(gb->buff); }
