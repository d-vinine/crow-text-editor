#include "gap_buffer.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

  FILE *fp;
  size_t fsize;

  gap_buffer_t gap_buff;
  size_t *line_lens;

  struct termios old;
} state_t;

int init_state(state_t *state, char *file_path) {
  state->mode = NORMAL;

  // open file and init buffer
  state->fp = fopen(file_path, "r+");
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

  raw = state->old;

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

int write_file(state_t *state) {
  rewind(state->fp);

  ftruncate(fileno(state->fp), 0);

  size_t gap_start = state->gap_buff.gap_start;
  size_t gap_size = state->gap_buff.gap_size;
  size_t text_size = state->gap_buff.text_size;

  if (fwrite(state->gap_buff.buff, 1, gap_start, state->fp) < gap_start)
    return -1;

  if (fwrite(&state->gap_buff.buff[gap_start + gap_size], 1,
             text_size - gap_start, state->fp) < text_size - gap_start)
    return -1;

  return 0;
}

int display_contents(state_t *state) {
  printf("\033[H\033[J"); // clear

  gap_buffer_t *gb = &state->gap_buff;

  size_t line = 0;

  for (size_t i = 0; i < gb->gap_start; i++) {
    if (gb->buff[i] == '\n') {
      putchar('\r');
    }
    putchar(gb->buff[i]);
  }

  for (size_t i = 0; i < gb->text_size - gb->gap_start; i++) {
    if (gb->buff[gb->gap_start + gb->gap_size + i] == '\n') {
      putchar('\r');
    }
    putchar(gb->buff[gb->gap_start + gb->gap_size + i]);
  }

  switch (state->mode) {

  case INSERT:
    printf("Mode: INSERT\r\n");
    break;

  case NORMAL:
    printf("Mode: NORMAL\r\n");
    break;

  case COMMAND:
    printf("Mode: COMMAND\r\n");
    break;
  }

  printf("\033[%ld;%ldH", state->c_row + 1, state->c_col + 1);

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
  size_t eol = gb_get_eol(&state.gap_buff, 0);
  size_t last_line = gb_get_last_line(&state.gap_buff);

  int run = 1;
  while (run) {
    if (display_contents(&state) < 0) {
      goto err_return;
    }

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

        case 'a':
          gb_gap_goto(&state.gap_buff, state.c_row, ++state.c_col);
          printf("\e[5 q");
          next_mode = INSERT;
          break;

        case 'o':
          gb_gap_goto(&state.gap_buff, state.c_row, eol);
          gb_insert(&state.gap_buff, '\n');
          state.c_row++;
          state.c_col = 0;
          last_line++;
          eol = 1;

          next_mode = INSERT;
          printf("\e[5 q");
          break;

        case ':':
          next_mode = COMMAND;
          break;

        case 'j':
          if (state.c_row + 1 < last_line) {
            state.c_row++;
            eol = gb_get_eol(&state.gap_buff, state.c_row);
            state.c_col = (state.c_col + 1 > eol) ? eol - 1 : state.c_col;
          }

          break;

        case 'k':
          if (state.c_row > 0) {
            state.c_row--;
            eol = gb_get_eol(&state.gap_buff, state.c_row);
            state.c_col = (state.c_col + 1 > eol) ? eol - 1 : state.c_col;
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
        switch (c) {

        case 0x1b:
          printf("\e[0 q");
          eol = gb_get_eol(&state.gap_buff, state.c_row);
          next_mode = NORMAL;
          break;

        case 0x7f:
        case 0x08:
          if (gb_delete(&state.gap_buff) == '\n') {
            state.c_row--;
            eol = gb_get_eol(&state.gap_buff, state.c_row);
            last_line = gb_get_last_line(&state.gap_buff);
          }
          state.c_col = state.c_col > 0 ? state.c_col - 1 : eol;
          break;

        case '\n':
          gb_insert(&state.gap_buff, c);
          state.c_row++;
          state.c_col = 0;
          last_line = gb_get_last_line(&state.gap_buff);
          break;

        default:
          gb_insert(&state.gap_buff, c);
          state.c_col++;
        }

        break;

      case COMMAND:
        switch (c) {

        case 'w':
          if (write_file(&state) < 0)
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

      state.mode = next_mode;
    }
  }

  deinit_state(&state);
  return 0;

err_return:
  deinit_state(&state);
  perror("crow");
  return -1;
}
