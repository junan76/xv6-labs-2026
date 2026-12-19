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
dumpi(char *data, int len)
{
  int x;

  if (len < sizeof(x)) {
    fprintf(2, "memdump: not enough data for 'i'\n");
    return -1;
  }

  memcpy(&x, data, sizeof(x));
  printf("%d\n", x);

  return sizeof(x);
}

int
dumpp(char *data, int len)
{
  long x;

  if (len < sizeof(x)) {
    fprintf(2, "memdump: not enough data for 'p'\n");
    return -1;
  }

  memcpy(&x, data, sizeof(x));
  printf("%lx\n", x);

  return sizeof(x);
}

int
dumph(char *data, int len)
{
  short x;

  if (len < sizeof(x)) {
    fprintf(2, "memdump: not enough data for 'h'\n");
    return -1;
  }

  memcpy(&x, data, sizeof(x));
  printf("%d\n", x);

  return sizeof(x);
}

int
dumpc(char *data, int len)
{
  char x;

  if (len < sizeof(x)) {
    fprintf(2, "memdump: not enough data for 'c'\n");
    return -1;
  }

  x = *data;
  printf("%c\n", x);

  return sizeof(x);
}

int
dumps(char *data, int len)
{
  char *x;

  if (len < sizeof(x)) {
    fprintf(2, "memdump: not enough data for 's'\n");
    return -1;
  }

  memcpy(&x, data, sizeof(x));
  printf("%s\n", x);

  return sizeof(x);
}

int
dumpS(char *data, int len)
{
  int n;

  for (n = 0; n < len; n++) {
    if (data[n]) {
      printf("%c", data[n]);
    } else {
      n++;
      break;
    }
  }

  if (n > 0)
    printf("\n");
  return n;
}

void
memdump(char *fmt, char *data, int len)
{
  int n = 0;

  while (*fmt) {
    switch (*fmt) {
    case 'i':
      n = dumpi(data, len);
      break;
    case 'p':
      n = dumpp(data, len);
      break;
    case 'h':
      n = dumph(data, len);
      break;
    case 'c':
      n = dumpc(data, len);
      break;
    case 's':
      n = dumps(data, len);
      break;
    case 'S':
      n = dumpS(data, len);
      break;
    default:
      n = -1;
      fprintf(2, "memdump: invalid fmt '%c'\n", *fmt);
      break;
    }

    if (n < 0)
      break;
    else {
      data += n;
      len -= n;
    }

    fmt++;
  }
}
