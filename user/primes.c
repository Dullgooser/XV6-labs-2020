#include "kernel/types.h"
#include "user/user.h"

// 从一个管道中不断读整数，
// 取第一个作为 prime，打印；
// 然后过滤掉其余能被 prime 整除的数，
// 把剩下的写入一个新的管道，并 fork 出下一层继续处理。
void
primes(int left)
{
  int p;
  int n;

  // 从 left 这个管道中读第一个数，作为本层的 prime。
  if (read(left, &p, sizeof(p)) != sizeof(p)) {
    // 没读到，说明没有更多数字了，直接退出。
    close(left);
    exit(0);
  }

  // 打印当前这一层的素数
  printf("prime %d\n", p);

  // 为下一层准备一个新的管道
  int fd[2];
  if (pipe(fd) < 0) {
    fprintf(2, "pipe error\n");
    close(left);
    exit(1);
  }

  int pid = fork();
  if (pid < 0) {
    fprintf(2, "fork error\n");
    close(left);
    close(fd[0]);
    close(fd[1]);
    exit(1);
  }

  if (pid == 0) {
    // 子进程：成为下一层的 primes 处理者
    close(fd[1]);   // 子进程只需要读 fd[0]
    close(left);    // 旧的管道不再需要
    primes(fd[0]);  // 递归处理下一层
    // primes 返回就直接退出
    exit(0);
  } else {
    // 父进程：负责从 left 读剩下的数，过滤后写入 fd[1]
    close(fd[0]);   // 父进程不读新管道，只写
    while (read(left, &n, sizeof(n)) == sizeof(n)) {
      if (n % p != 0) {
        // 不能被当前 prime 整除，写入下一层管道
        write(fd[1], &n, sizeof(n));
      }
      // 能整除就丢掉
    }
    // 输入用完，关闭本进程使用的 fd
    close(left);
    close(fd[1]);
    // 等待子进程处理完
    wait(0);
    exit(0);
  }
}

int
main(int argc, char *argv[])
{
  int fd[2];

  if (pipe(fd) < 0) {
    fprintf(2, "pipe error\n");
    exit(1);
  }

  int pid = fork();
  if (pid < 0) {
    fprintf(2, "fork error\n");
    close(fd[0]);
    close(fd[1]);
    exit(1);
  }

  if (pid == 0) {
    // 子进程：作为 primes 的第一层
    close(fd[1]);    // 只读，不写
    primes(fd[0]);   // 从 fd[0] 读入 2..N
    exit(0);
  } else {
    // 父进程：往管道中写入初始的数字序列
    close(fd[0]);    // 只写，不读

    // 题目里一般是写入 2..35，你也可以写 2..N
    for (int i = 2; i <= 35; i++) {
      write(fd[1], &i, sizeof(i));
    }

    close(fd[1]);    // 写完，关闭写端，通知子进程“没有更多数据了”
    wait(0);         // 等待子进程处理完全部 primes
    exit(0);
  }
}
