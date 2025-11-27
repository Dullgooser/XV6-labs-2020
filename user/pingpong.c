#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int p2c[2];  // parent -> child
  int c2p[2];  // child  -> parent
  char buf = 'X';
  int pid;

  pipe(p2c);
  pipe(c2p);

  pid = fork();
  if(pid < 0){
    fprintf(2, "fork error\n");
    exit(1);
  }

  if(pid == 0){
    // ------------ 子进程 ------------
    close(p2c[1]); // 子只从 p2c 读，不写
    close(c2p[0]); // 子只往 c2p 写，不读

    // 先从父进程那边读一个字节
    read(p2c[0], &buf, 1);
    printf("%d: received ping\n", getpid());

    // 再把这个字节写回给父进程
    write(c2p[1], &buf, 1);

    // 用完的 fd 关掉
    close(p2c[0]);
    close(c2p[1]);

    exit(0);
  } else {
    // ------------ 父进程 ------------
    close(p2c[0]); // 父只往 p2c 写，不读
    close(c2p[1]); // 父只从 c2p 读，不写

    // 父先给子发一个字节（相当于 ping）
    write(p2c[1], &buf, 1);

    // 再从子那边读回一个字节（相当于 pong）
    read(c2p[0], &buf, 1);
    printf("%d: received pong\n", getpid());

    // 用完关掉
    close(p2c[1]);
    close(c2p[0]);

    exit(0);
  }
}
