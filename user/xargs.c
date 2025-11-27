#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  // 要求至少传入一个命令，比如：xargs echo
  if (argc < 2) {
    fprintf(2, "usage: xargs <command> [args...]\n");
    exit(1);
  }

  char line[128];        // 存一行输入
  int len = 0;           // 当前这一行已经读了多少字符
  char c;

  // 一直从标准输入读字符（fd=0）
  while (read(0, &c, 1) == 1) {
    if (c == '\n') {
      // 遇到换行，说明读完了一行
      if (len == 0) {
        // 空行就忽略
        continue;
      }

      line[len] = 0;   // 手动加上字符串结束符 '\0'

      // 构造传给 exec 的参数数组
      // argv[1..argc-1] 是原本命令和固定参数
      // 我们再加上 line 作为最后一个参数
      char *args[32];
      int i;
      for (i = 1; i < argc; i++) {
        args[i - 1] = argv[i];
      }
      args[argc - 1] = line;  // 把这一行当作一个新的参数
      args[argc] = 0;         // 参数数组最后一个必须是 0

      int pid = fork();
      if (pid == 0) {
        // 子进程：真正去执行命令
        exec(argv[1], args);
        // 如果 exec 失败才会走到这里
        fprintf(2, "xargs: exec failed\n");
        exit(1);
      } else if (pid > 0) {
        // 父进程：等待子进程结束，再读下一行
        wait(0);
      } else {
        fprintf(2, "xargs: fork failed\n");
        exit(1);
      }

      // 一行处理完，重置 len，准备下一行
      len = 0;
    } else {
      // 普通字符，累积到当前这一行中
      if (len + 1 < sizeof(line)) {  // 预留一个位置给 '\0'
        line[len++] = c;
      }
      // 否则行太长，超出的部分直接丢弃（简单处理）
    }
  }

  // 如果输入最后一行没有以 '\n' 结尾，也要处理一下
  if (len > 0) {
    line[len] = 0;

    char *args[32];
    int i;
    for (i = 1; i < argc; i++) {
      args[i - 1] = argv[i];
    }
    args[argc - 1] = line;
    args[argc] = 0;

    int pid = fork();
    if (pid == 0) {
      exec(argv[1], args);
      fprintf(2, "xargs: exec failed\n");
      exit(1);
    } else if (pid > 0) {
      wait(0);
    } else {
      fprintf(2, "xargs: fork failed\n");
      exit(1);
    }
  }

  exit(0);
}
