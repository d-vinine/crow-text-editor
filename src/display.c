#include "display.h"
#include <stddef.h>
#include <stdio.h>

void display_content(viewport_t *vp, const gap_buffer_t *gb, const char *mode) {
  char *buff = gb->buff;
  size_t gap_start = gb->gap_start;
  size_t gap_size = gb->gap_size;
  size_t size = gb->text_size;

  printf("\033[H\033[J"); // clear

  vp->gutter_width = 1;
  for (int n = vp->first_row + vp->screen_rows; n >= 10; n /= 10)
    vp->gutter_width++;

  size_t j = 0;
  size_t line = 0;

  while (line != vp->first_row) {
    size_t idx = (j < gap_start) ? j : j + gap_size;

    if (buff[idx] == '\n') {
      line++;
    }
    j++;
  }

  for (size_t i = 0; i < vp->screen_rows; i++) {
    if (j >= size) {
      printf("\033[2m~\033[0m ");
      printf("\r\n");
      continue;
    }
    printf("\033[2m%*zu\033[0m ", vp->gutter_width, vp->first_row + i);

    while (j < size) {
      size_t idx = (j < gap_start) ? j : j + gap_size;

      if (buff[idx] == '\n') {
        j++;
        break;
      }

      putchar(buff[idx]);
      j++;
    }

    printf("\r\n");
  }

  printf("MODE: %s", mode);
  fflush(stdout);
}

void display_cursor(viewport_t *vp, const size_t c_row, const size_t c_col) {
  printf("\033[%ld;%ldH", c_row + 1 - vp->first_row, c_col + 2 + vp->gutter_width);
  fflush(stdout);
}

void display_cmd_line(const viewport_t *vp, char *cmd);

void display_scroll_down(viewport_t *vp) { vp->first_row++; }

void display_scroll_up(viewport_t *vp) {
  if (vp->first_row > 0)
    vp->first_row--;
}
