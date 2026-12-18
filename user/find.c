#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "kernel/fs.h"
#include "user/user.h"

static char **cmd;
static int n_cmd;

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
    if (!strcmp(de.name, name)) {
      if (!n_cmd) {
        printf("%s\n", fp);
      } else {
        cmd[n_cmd - 2] = fp;
        if (fork() == 0) {
          exec(cmd[0], cmd);
        }
        wait(0);
      }
    }
    find(fp, name);
    free(fp);
  }

out:
  close(fd);
}

int
main(int argc, char *argv[])
{
  if (argc < 3) {
    fprintf(2, "USAGE: find <start> <target> [-exec] [cmd]...\n");
    exit(-1);
  } else if (argc == 3) {
    find(argv[1], argv[2]);

  } else if (argc > 4 && !strcmp(argv[3], "-exec")) {
    n_cmd = argc - 2;
    cmd = malloc(sizeof(char *) * n_cmd);
    memcpy(cmd, argv + 4, sizeof(char *) * (n_cmd - 1));
    cmd[n_cmd - 1] = 0;

    find(argv[1], argv[2]);
    free(cmd);

  } else {
    fprintf(2, "USAGE: find <start> <target> [-exec] [cmd]...\n");
    exit(-1);
  }
  exit(0);
}