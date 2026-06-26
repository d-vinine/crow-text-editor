#ifndef DISPLAY_H
#define DISPLAY_H

#include "gap_buffer.h"
#include <stdlib.h>

typedef struct {
  size_t screen_rows;
  size_t first_row;

  int gutter_width;
} viewport_t;
void display_content(viewport_t *vp, const gap_buffer_t *gb, const char *mode);
void display_cursor(viewport_t *vp, const size_t c_row, const size_t c_col);
void display_cmd_line(const viewport_t *vp, char *cmd);
void display_scroll_down(viewport_t *vp);
void display_scroll_up(viewport_t *vp);

#endif
