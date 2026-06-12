#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>


void prep_terminal() {
   
  return;
}

int display_contents(FILE *fp, long fsize) {
  char *buff = malloc(sizeof(char) * fsize);
  if (fread(buff, 1, fsize, fp) < (size_t)fsize) {
    if (ferror(fp)) {
      free(buff);
      return -1;
    }
  }

  fwrite(buff, 1, fsize, stdout);
  free(buff);
  return 0;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "usage: flute <path_to_file>\n");
    return -1;
  }

  char *file_path = argv[1];

  // setup terminal
  prep_terminal();

  // open file and get size
  FILE *fp = fopen(file_path, "r");
  if (!fp) {
    goto err_return;
  }

  long fsize;
  if (fseek(fp, 0, SEEK_END) < 0 || (fsize = ftell(fp)) < 0) {
    goto err_return;
  }
  rewind(fp);

  // display contents
  if (display_contents(fp, fsize) < 0)
    goto err_return;

  fclose(fp);
  return 0;

err_return:
  perror("flute");
  fclose(fp);
  return -1;
}
