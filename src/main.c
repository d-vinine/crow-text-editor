#include "gap_buffer.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

#define INITIAL_GAP_SIZE 20

typedef enum {
  NORMAL,
  INSERT,
} editor_mode_t;

typedef struct {
  editor_mode_t mode;

  FILE *fp;
  size_t fsize;

  gap_buffer_t gap_buff;

  struct termios old;
} state_t;

int init_state(state_t *state, char *file_path) {
  state->mode = NORMAL;

  // open file and init buffer
  state->fp = fopen(file_path, "r");
  if (!state->fp) {
    return -1;
  }

  long pos;
  if (fseek(state->fp, 0, SEEK_END) < 0 || (pos = ftell(state->fp)) < 0) {
    return -1;
  }
  state->fsize = pos;
  rewind(state->fp);

  if (gb_init(&state->gap_buff, state->fsize, INITIAL_GAP_SIZE) < 0)
    return -1;

  // prep terminal
  struct termios raw;

  if (tcgetattr(STDIN_FILENO, &state->old) < 0)
    return -1;

  raw.c_lflag &= ~(ICANON | ECHO);
  raw.c_cc[VTIME] = 0;
  raw.c_cc[VMIN] = 1;

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0)
    return -1;

  return 0;
}

int deinit_state(state_t *state) {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &state->old) < 0)
    return -1;

  gb_clean(&state->gap_buff);
  fclose(state->fp);
  return 0;
}

int read_file(state_t *state) {
  if (fread(&state->gap_buff.buff[INITIAL_GAP_SIZE], 1, state->fsize,
            state->fp) < 1) {
    if (ferror(state->fp))
      return -1;
  }

  return 0;
}

int display_contents(state_t *state) {
  printf("\033[H\033[J"); // clear

  gap_buffer_t *gb = &state->gap_buff;
  size_t c_row = 0, c_col = 0;

  for (size_t i = 0; i < gb->gap_start; i++) {
    if (gb->buff[i] == '\n') {
      putchar('\r');

      c_col = 0;
      c_row++;
    } else {
      c_col++;
    }

    putchar(gb->buff[i]);
  }
  for (size_t i = 0; i < gb->text_size - gb->gap_start; i++) {
    if (gb->buff[gb->gap_start + gb->gap_size + i] == '\n') {
      putchar('\r');
    }

    putchar(gb->buff[gb->gap_start + gb->gap_size + i]);
  }
  if (state->mode == INSERT) {
    printf("Mode: INSERT\r\n");
  } else {
    printf("Mode: NORMAL\r\n");
  }

  printf("\033[%ld;%ldH", c_row + 1, c_col + 1);

  fflush(stdout);
  return 0;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: crow <path_to_file>\n");
    return -1;
  }

  char *file_path = argv[1];

  // setup terminal
  state_t state = {0};
  init_state(&state, file_path);

  if (read_file(&state) < 0)
    goto err_return;

  int run = 1;
  char c;
  while (run) {
    if (display_contents(&state) < 0) {
      goto err_return;
    }

    char c;
    if (read(STDIN_FILENO, &c, 1) == 1) {
      editor_mode_t next_mode;
      switch (state.mode) {

      case NORMAL:
        switch (c) {
        case '`':
          run = 0;
          break;

        case 'i':
          next_mode = INSERT;
          break;

        case 'h':
          gb_mv_left(&state.gap_buff);
          break;

        case 'l':
          gb_mv_right(&state.gap_buff);
          break;

        case 'x':
          gb_mv_right(&state.gap_buff);
          gb_delete(&state.gap_buff);
          break;
        }

        break;

      case INSERT:
        switch (c) {

        case 0x1b:
          next_mode = NORMAL;
          break;

        case 0x08:
          gb_delete(&state.gap_buff);
          break;

        default:
          gb_insert(&state.gap_buff, c);
        }

        break;
      }

      state.mode = next_mode;
    }
  }

  deinit_state(&state);
  return 0;

err_return:
  perror("crow");
  deinit_state(&state);
  return -1;
}
