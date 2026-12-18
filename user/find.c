#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "kernel/fs.h"
#include "user/user.h"

char *
full_path(char *parent, char *child)
{
  char *path;
  int n1, n2;

  n1 = strlen(parent);
  n2 = strlen(child);
  path = malloc(n1 + n2 + 2);

  memcpy(path, parent, n1);
  memcpy(path + n1 + 1, child, n2);
  *(path + n1) = '/';
  *(path + n1 + n2 + 1) = '\0';

  return path;
}

void
find(char *path, char *name)
{
  int fd;
  struct stat st;
  struct dirent de;

  fd = open(path, O_RDONLY);
  if (fd < 0)
    return;

  if (fstat(fd, &st) < 0 || st.type != T_DIR)
    goto out;

  while (read(fd, &de, sizeof(de)) == sizeof(de)) {
    if (de.inum == 0 || !strcmp(de.name, ".") || !strcmp(de.name, ".."))
      continue;

    char *fp = full_path(path, de.name);
    if (!strcmp(de.name, name))
      printf("%s\n", fp);
    find(fp, name);
    free(fp);
  }

out:
  close(fd);
}

int
main(int argc, char *argv[])
{
  find(argv[1], argv[2]);
  exit(0);
}