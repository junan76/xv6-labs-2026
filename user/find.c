#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "kernel/fs.h"
#include "kernel/param.h"
#include "user/user.h"

static char *cmd[MAXARG];
static int ncmd;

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
  char file_name[DIRSIZ + 1];

  fd = open(path, O_RDONLY);
  if (fd < 0)
    return;

  if (fstat(fd, &st) < 0 || st.type != T_DIR)
    goto out;

  while (read(fd, &de, sizeof(de)) == sizeof(de)) {
    if (de.inum == 0)
      continue;

    memset(file_name, 0, sizeof(file_name));
    memcpy(file_name, de.name, DIRSIZ);

    if (!strcmp(de.name, ".") || !strcmp(de.name, ".."))
      continue;

    char *fp = full_path(path, file_name);
    if (!strcmp(file_name, name)) {
      if (!ncmd) {
        printf("%s\n", fp);
      } else {
        cmd[ncmd] = fp;
        if (fork() == 0) {
          exec(cmd[0], cmd);
          fprintf(2, "find: exec %s failed\n", cmd[0]);
          exit(-1);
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
    ncmd = argc - 4;

    if (ncmd + 2 > MAXARG) {
      fprintf(2, "find: exec too many cmds\n");
      exit(-1);
    }

    memcpy(cmd, argv + 4, sizeof(char *) * ncmd);
    cmd[ncmd + 1] = 0;

    find(argv[1], argv[2]);
  } else {
    fprintf(2, "USAGE: find <start> <target> [-exec] [cmd]...\n");
    exit(-1);
  }
  exit(0);
}