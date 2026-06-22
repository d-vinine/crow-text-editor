#ifndef __DISPLAY_H__
#define __DISPLAY_H__

#include "gap_buffer.h"
#include <stdlib.h>

typedef struct {
  size_t screen_rows;
  size_t first_row;
} viewport_t;
void display_content(const viewport_t *vp, const gap_buffer_t *gb,
                     const size_t c_row, const size_t c_col);
void display_status_line(const viewport_t *vp, const char *mode);
void display_cmd_line(const viewport_t *vp, char *cmd);
void display_scroll_down(viewport_t *vp);
void display_scroll_up(viewport_t *vp);

#endif // !__DISPLAY_H__
