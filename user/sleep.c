#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc < 2) {
    fprintf(2, "USAGE: %s <ticks>\n", argv[0]);
    exit(1);
  }

  int ticks = atoi(argv[1]);
  pause(ticks);

  exit(0);
}
