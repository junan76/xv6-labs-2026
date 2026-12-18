#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "kernel/fs.h"
#include "user/user.h"

void
concat_path(char *path, char *parent, char *child)
{
  int np = strlen(parent);
  int nc = strlen(child);

  memcpy(path, parent, np);
  path[np] = '/';
  path += (np + 1);

  memcpy(path, child, nc);
  path[nc] = '\0';
}

void
find(char *path, char *name)
{
  struct stat st;
  struct dirent entry;
  int fd;
  char *fullpath;

  if (stat(path, &st) < 0 || st.type != T_DIR)
    return;

  fd = open(path, O_RDONLY);
  if (fd < 0) {
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  while (read(fd, &entry, sizeof(entry)) == sizeof(entry)) {
    fullpath = malloc(strlen(path) + strlen(entry.name) + 2);
    concat_path(fullpath, path, entry.name);

    if (!strcmp(name, entry.name)) {
      printf("%s\n", fullpath);
    }
    find(fullpath, name);

    free(fullpath);
  }
}

int
main(int argc, char *argv[])
{
  find(argv[1], argv[2]);
  exit(0);
}