#include "display.h"
#include "file_handler.h"
#include "gap_buffer.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/termios.h>
#include <termios.h>
#include <unistd.h>

#define INITIAL_GAP_SIZE 20

typedef enum { 
  NORMAL,
  INSERT,
  COMMAND,
} editor_mode_t;

typedef struct {
  editor_mode_t mode;

  size_t c_row, c_col;

  gap_buffer_t gap_buff;
} state_t;

int init_state(state_t *state, file_ctx_t *f_ctx, struct termios *old,
               char *file_path) {
  state->mode = NORMAL;

  // open file and init buffer
  if (file_open(f_ctx, file_path) < 0)
    return -1;

  if (gb_init(&state->gap_buff, f_ctx->fsize, INITIAL_GAP_SIZE) < 0)
    return -1;

  // prep terminal
  struct termios raw;

  if (tcgetattr(STDIN_FILENO, old) < 0)
    return -1;

  raw = *old;

  raw.c_lflag &= ~(ICANON | ECHO);
  raw.c_cc[VTIME] = 0;
  raw.c_cc[VMIN] = 1;

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0)
    return -1;

  return 0;
}

int deinit_state(state_t *state, file_ctx_t *f_ctx, struct termios *old) {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, old) < 0)
    return -1;

  gb_clean(&state->gap_buff);
  fclose(f_ctx->fp);
  return 0;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: crow <path_to_file>\n");
    return -1;
  }

  char *file_path = argv[1];

  struct winsize ws;

  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1) {
    goto err_return;
  }

  // setup terminal
  state_t state = {0};
  file_ctx_t f_ctx = {0};
  viewport_t vp = {0};
  struct termios old;
  vp.first_row = 0;
  vp.screen_rows = ws.ws_row - 1;

  if (init_state(&state, &f_ctx, &old, file_path) < 0)
    goto err_return;

  if (file_read(&f_ctx, &state.gap_buff.buff[state.gap_buff.gap_size]) < 0)
    goto err_return;

  size_t eol = gb_get_eol(&state.gap_buff, 0);
  size_t last_line = gb_get_last_line(&state.gap_buff);

  display_content(&vp, &state.gap_buff, "NORMAL");
  display_cursor(&vp, state.c_row, state.c_col);
  int run = 1;
  while (run) {
    char c;
    if (read(STDIN_FILENO, &c, 1) == 1) {
      editor_mode_t next_mode = state.mode;
      switch (state.mode) {

      case NORMAL:
        switch (c) {

        case 'i':
          gb_gap_goto(&state.gap_buff, state.c_row, state.c_col);
          printf("\e[5 q");
          next_mode = INSERT;
          break;

        case 'I':
          state.c_col = 0;
          gb_gap_goto(&state.gap_buff, state.c_row, state.c_col);
          printf("\e[5 q");
          next_mode = INSERT;
          break;

        case 'a':
          gb_gap_goto(&state.gap_buff, state.c_row, ++state.c_col);
          printf("\e[5 q");
          next_mode = INSERT;
          break;

        case 'A':
          state.c_col = eol;
          gb_gap_goto(&state.gap_buff, state.c_row, state.c_col);
          printf("\e[5 q");
          next_mode = INSERT;
          break;

        case 'o':
          gb_gap_goto(&state.gap_buff, state.c_row, eol);
          gb_insert(&state.gap_buff, '\n');
          state.c_row++;
          state.c_col = 0;
          last_line++;
          eol = 0;

          next_mode = INSERT;
          printf("\e[5 q");
          break;

        case ':':
          next_mode = COMMAND;
          break;

        case 'j':
          if (state.c_row + 1 == vp.screen_rows + vp.first_row) {
            display_scroll_down(&vp);
            switch (state.mode) {
            case INSERT:
              display_content(&vp, &state.gap_buff, "INSERT");
              break;
            case NORMAL:
              display_content(&vp, &state.gap_buff, "NORMAL");
              break;
            case COMMAND:
              display_content(&vp, &state.gap_buff, "COMMAND");
              break;
            }
          }

          if (state.c_row + 1 < last_line) {
            state.c_row++;
            eol = gb_get_eol(&state.gap_buff, state.c_row);
            state.c_col =
                (eol == 0) ? 0 : (state.c_col >= eol ? eol - 1 : state.c_col);
          }

          break;

        case 'k':
          if (state.c_row <= vp.first_row) {
            display_scroll_up(&vp);
            switch (state.mode) {
            case INSERT:
              break;
            case NORMAL:
              display_content(&vp, &state.gap_buff, "NORMAL");
              break;
            case COMMAND:
              display_content(&vp, &state.gap_buff, "COMMAND");
              break;
            }
          }

          if (state.c_row > vp.first_row) {
            state.c_row--;
            eol = gb_get_eol(&state.gap_buff, state.c_row);
            state.c_col =
                (eol == 0) ? 0 : (state.c_col >= eol ? eol - 1 : state.c_col);
          }

          break;

        case 'h':
          if (state.c_col > 0)
            state.c_col--;
          break;

        case 'l':
          if (state.c_col + 1 < eol)
            state.c_col++;
          break;
        }

        break;

      case INSERT:
        display_cursor(&vp, state.c_row, state.c_col);
        switch (c) {

        case 0x1b:
          printf("\e[0 q");
          eol = gb_get_eol(&state.gap_buff, state.c_row);
          state.c_col =
              (eol == 0) ? 0 : (state.c_col >= eol ? eol - 1 : state.c_col);

          next_mode = NORMAL;
          break;

        case 0x7f:
        case 0x08:
          if (gb_delete(&state.gap_buff) == '\n') {
            state.c_row--;
            last_line--;
          }
          eol = gb_get_eol(&state.gap_buff, state.c_row);
          state.c_col = state.c_col > 0 ? state.c_col - 1 : eol;
          break;

        case '\n':
          gb_insert(&state.gap_buff, c);
          state.c_row++;
          state.c_col = 0;
          last_line = gb_get_last_line(&state.gap_buff);
          break;

        case '\t':
          gb_insert(&state.gap_buff, ' ');
          gb_insert(&state.gap_buff, ' ');
          state.c_col += 2;
          break;

        default:
          gb_insert(&state.gap_buff, c);
          state.c_col++;
        }
        switch (state.mode) {
        case INSERT:
          display_content(&vp, &state.gap_buff, "INSERT");
          break;
        case NORMAL:
          display_content(&vp, &state.gap_buff, "NORMAL");
          break;
        case COMMAND:
          display_content(&vp, &state.gap_buff, "COMMAND");
          break;
        }

        break;

      case COMMAND:
        switch (c) {

        case 'w':
          gb_gap_goto(&state.gap_buff, 0, 0);
          if (file_write(&f_ctx, state.gap_buff.buff + state.gap_buff.gap_size,
                         state.gap_buff.text_size) < 0)
            goto err_return;
          break;

        case 'q':
          run = 0;
          break;

        case '\n':
        case 0x1b:
          next_mode = NORMAL;
          break;
        }

        break;
      }

      display_cursor(&vp, state.c_row, state.c_col);
      state.mode = next_mode;
    }
  }

  deinit_state(&state, &f_ctx, &old);
  return 0;

err_return:
  deinit_state(&state, &f_ctx, &old);
  perror("crow");
  return -1;
}
