#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"

int
main(int argc, char *argv[])
{
  char *data = sbrk(28 * 4096);
  char *p = data;
  const char *tag = "Here it is: ";

  while (p < data + 28 * 4096) {

    int i = 0;
    while (p[i] == tag[i]) {
      i++;
    }

    if (i == strlen(tag)) {
      printf("%s\n", p + i);
      break;
    } else {
      p++;
    }
  }
  exit(0);
}
