#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

/**
* For each input file, sixfive must print all the numbers in the file 
* that are multiples of 5 or 6. Numbers are a sequence of decimal digits 
* separated by characters in the string " -\r\t\n./,". Thus, for the six 
* in "xv6" sixfive shouldn't print 6 but, for example, "/6," it should. 
* If no command-line arguments are specified, sixfive should read from 
* its standard input. If a command-line argument specifies a file for 
* which open fails, sixfive should print sixfive: cannot open xxx, where 
* xxx is the file name.
*/

#define isnum(c)     ((c) >= '0' && (c) <= '9')
#define issep(c)     (strchr(seps, c))
#define issixfive(n) ((n) % 5 == 0 || (n) % 6 == 0)

enum {
  START,
  NUMBER,
  INVALID,
};

static const char *seps = " -\r\t\n./,";

/* TODO: simplify the FMA*/
void
sixfive(int fd)
{
  char buf[512];
  int len;

  int num = 0;
  char state = START;
  char c;

  while ((len = read(fd, buf, 512)) > 0) {
    for (int i = 0; i < len; i++) {
      c = buf[i];

      switch (state) {
      case START:
        if (isnum(c)) {
          num = num * 10 + (c - '0');
          state = NUMBER;
        } else if (!issep(c)) {
          state = INVALID;
        }
        break;

      case NUMBER:
        if (isnum(c))
          num = num * 10 + (c - '0');
        else if (issep(c)) {
          if (issixfive(num))
            fprintf(1, "%d\n", num);
          num = 0;
          state = START;
        } else {
          state = INVALID;
        }
        break;

      case INVALID:
        if (issep(c)) {
          num = 0;
          state = START;
        }
        break;
      }
    }
  }

  if (state == NUMBER && issixfive(num)) {
    fprintf(1, "%d\n", num);
  }
}

int
main(int argc, char *argv[])
{
  if (argc <= 1) {
    sixfive(0);
    exit(0);
  }

  for (int i = 1; i < argc; i++) {
    int fd = open(argv[i], O_RDONLY);
    if (fd < 0) {
      fprintf(1, "sixfive: cannot open %s\n", argv[i]);
      continue;
    }

    sixfive(fd);
    close(fd);
  }

  exit(0);
}
