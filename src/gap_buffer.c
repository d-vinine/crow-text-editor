#include "gap_buffer.h"
#include <stdio.h>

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

    for (int i = 0; i < gb->gap_start; i++) {
      new_buff[i] = gb->buff[i];
    }
    for (int i = 0; i < gb->text_size - gb->gap_start; i++) {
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

void gb_delete(gap_buffer_t *gb) {
  if (gb->gap_start > 0) {
    gb->gap_start--;
    gb->gap_size++;
    gb->text_size--;
  }
}

void gb_clean(gap_buffer_t *gb) { free(gb->buff); }
