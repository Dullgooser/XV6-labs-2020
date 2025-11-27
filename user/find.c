#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

// 在 path 目录下找到文件名为 target 的所有文件，并打印完整路径。
void
find(char *path, char *target)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  // 打开当前目录或文件
  if ((fd = open(path, 0)) < 0) {
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  // 获取文件状态，判断是文件还是目录
  if (fstat(fd, &st) < 0) {
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  // 如果 path 对应的就是一个文件
  if (st.type == T_FILE) {
    // 比较文件名是否相等
    // basename(path) 与 target 比较
    char *filename = path;
    for (char *q = path; *q; q++) {
      if (*q == '/')
        filename = q + 1;
    }
    if (strcmp(filename, target) == 0)
      printf("%s\n", path);
    close(fd);
    return;
  }

  // 如果是目录，则递归遍历目录内容
  if (st.type == T_DIR) {
    // 构造路径前缀 buf，例如 path="/a"，最后形成 "/a/<filename>"
    if (strlen(path) + 1 + DIRSIZ + 1 > sizeof(buf)) {
      // 路径过长
      close(fd);
      return;
    }

    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';  // 现在 buf 例如变成 "dir1/"，等待拼上名字

    // 遍历目录项
    while (read(fd, &de, sizeof(de)) == sizeof(de)) {
      // 忽略空项
      if (de.inum == 0)
        continue;

      // 忽略 "." 和 ".."
      if (strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
        continue;

      // 拼上当前目录项的名字
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;

      // 递归 find(buf)
      find(buf, target);
    }
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  if (argc != 3) {
    fprintf(2, "usage: find <path> <filename>\n");
    exit(1);
  }

  find(argv[1], argv[2]);
  exit(0);
}
