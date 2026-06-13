#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

typedef enum {
  NORMAL,
  INSERT,
} editor_mode_t;

typedef struct {
  char *buff;

} gap_buffer_t;

typedef struct {
  editor_mode_t mode;
  size_t c_row, c_col; // cursor position

  FILE *fp;
  size_t fsize;

  char *buff;

  struct termios old;
} state_t;

int init_state(state_t *state, char *file_path) {
  state->mode = NORMAL;
  state->c_row = 0;
  state->c_col = 0;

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

  state->buff = malloc(sizeof(char) * state->fsize);

  // prep terminal
  struct termios raw;

  if (tcgetattr(STDIN_FILENO, &state->old) < 0)
    return -1;

  cfmakeraw(&raw);

  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0)
    return -1;

  return 0;
}

int deinit_state(state_t *state) {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &state->old) < 0)
    return -1;

  fclose(state->fp);
  free(state->buff);
  return 0;
}

int read_file(state_t *state) {
  if (fread(state->buff, 1, state->fsize, state->fp) < (size_t)state->fsize) {
    if (ferror(state->fp)) {
      return -1;
    }
  }

  return 0;
}

int display_contents(state_t *state) {
  printf("\033[H\033[J");
  for (int i = 0; i < state->fsize - 1; i++) {
    if (state->buff[i] == '\n') {
      printf("\r\n");
    } else {
      putchar(state->buff[i]);
    }
  }
  printf("\r\n");

  printf("\033[%ld;%ldH", state->c_row + 1, state->c_col + 1);
  fflush(stdout);
  return 0;
}

int handle_input(state_t *state, char c) {
  switch (state->mode) {
  case NORMAL:
    switch (c) {
    case 'l':
      state->c_col++;
      break;
    case 'h':
      if (state->c_col > 0)
        state->c_col--;
      break;
    case 'j':
      state->c_row++;
      break;
    case 'k':
      if (state->c_row > 0)
        state->c_row--;
      break;
    }
  case INSERT:
    return 0;
  }

  return 0;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: flute <path_to_file>\n");
    return -1;
  }

  char *file_path = argv[1];

  // setup terminal
  state_t state = {0};
  init_state(&state, file_path);

  // display contents
  if (read_file(&state) < 0)
    goto err_return;

  int run = 1;
  char c;
  while (run) {
    if (display_contents(&state) < 0) {
      goto err_return;
    }
    if (read(STDIN_FILENO, &c, 1) == 1) {
      editor_mode_t next_mode = state.mode;
      switch (c) {
      case 'q':
        run = 0;
        break;
      case 'i':
        if (state.mode == NORMAL)
          next_mode = INSERT;
        break;
      case '\x1b':
        next_mode = NORMAL;
        break;
      default:
        handle_input(&state, c);
      }
      state.mode = next_mode;
    }
  }

  deinit_state(&state);
  return 0;

err_return:
  perror("flute");
  deinit_state(&state);
  return -1;
}
