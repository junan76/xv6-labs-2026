#include "kernel/types.h"
#include "user/user.h"
#include "kernel/fcntl.h"

void memdump(char *fmt, char *data, int len);

int
main(int argc, char *argv[])
{
  if (argc == 1) {
    printf("Example 1:\n");
    int a[2] = {61810, 2026};
    memdump("ii", (char *)a, sizeof(a));

    printf("Example 2:\n");
    memdump("S", "a string", sizeof("a string"));

    printf("Example 3:\n");
    char *s = "another";
    memdump("s", (char *)&s, sizeof(s));

    struct sss {
      char *ptr;
      int num1;
      short num2;
      char byte;
      char bytes[8];
    } example;

    example.ptr = "hello";
    example.num1 = 1819438967;
    example.num2 = 100;
    example.byte = 'z';
    strcpy(example.bytes, "xyzzy");

    printf("Example 4:\n");
    memdump("pihcS", (char *)&example, sizeof(example));

    printf("Example 5:\n");
    memdump("sccccc", (char *)&example, sizeof(example));
  } else if (argc == 2) {
    // format in argv[1], up to 512 bytes of data from standard input.
    char data[512];
    int n = 0;
    memset(data, '\0', sizeof(data));
    while (n < sizeof(data)) {
      int nn = read(0, data + n, sizeof(data) - n);
      if (nn <= 0)
        break;
      n += nn;
    }
    memdump(argv[1], data, n);
  } else {
    printf("Usage: memdump [format]\n");
    exit(1);
  }
  exit(0);
}

int
dumpi(char *data, int *len)
{
  if (*len < 4) {
    fprintf(2, "memdump: not enough data for 'i'\n");
    return -1;
  }

  int x = *((int *)data);
  printf("%d\n", x);

  *len -= 4;
  return 4;
}

int
dumpp(char *data, int *len)
{
  if (*len < 8) {
    fprintf(2, "memdump: not enough data for 'p'\n");
    return -1;
  }

  long x = *((long *)data);
  printf("%lx\n", x);

  *len -= 8;
  return 8;
}

int
dumph(char *data, int *len)
{
  if (*len < 2) {
    fprintf(2, "memdump: not enough data for 'h'\n");
    return -1;
  }

  short x = *((short *)data);
  printf("%d\n", x);

  *len -= 2;
  return 2;
}

int
dumpc(char *data, int *len)
{
  if (*len < 1) {
    fprintf(2, "memdump: not enough data for 'c'\n");
    return -1;
  }

  char x = *data;
  printf("%c\n", x);

  *len -= 1;
  return 1;
}

int
dumps(char *data, int *len)
{
  if (*len < 8) {
    fprintf(2, "memdump: not enough data for 'c'\n");
    return -1;
  }

  char *x = *((char **)data);
  printf("%s\n", x);

  *len -= 8;
  return 8;
}

int
dumpS(char *data, int *len)
{
  int n = 0;
  int null = 0;

  while (*len > 0 && !null) {
    if (*data)
      printf("%c", *data);
    else
      null = 1;

    data++;
    *len -= 1;
    n++;
  }

  printf("\n");
  return n;
}

void
memdump(char *fmt, char *data, int len)
{
  // Your code here.  `data` holds `len` valid bytes.
  int ret = 0;

  while (*fmt) {
    switch (*fmt) {
    case 'i':
      ret = dumpi(data, &len);
      break;
    case 'p':
      ret = dumpp(data, &len);
      break;
    case 'h':
      ret = dumph(data, &len);
      break;
    case 'c':
      ret = dumpc(data, &len);
      break;
    case 's':
      ret = dumps(data, &len);
      break;
    case 'S':
      ret = dumpS(data, &len);
      break;
    }

    if (ret < 0)
      break;
    else
      data += ret;

    fmt++;
  }
}
