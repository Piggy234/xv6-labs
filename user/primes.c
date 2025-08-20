#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// 子进程逻辑：从管道读数据，筛选后传给下一级
void primes(int p[]) {
  int first;  // 第一个读到的数（当前进程负责的质数）
  int n;      // 后续读到的数

  // 关闭管道写端（子进程只需要读）
  close(p[1]);

  // 读取第一个数：如果读不到，说明没有数据，直接退出
  if (read(p[0], &first, sizeof(first)) != sizeof(first)) {
    close(p[0]);
    return;
  }

  // 输出当前进程负责的质数
  printf("prime %d\n", first);

  // 创建新管道，用于给下一级进程传递数据
  int np[2];
  pipe(np);

  // 创建子进程（下一级筛选节点）
  if (fork() == 0) {
    // 子进程递归处理
    primes(np);
  } else {
    // 父进程（当前进程）继续筛选
    close(np[0]);  // 父进程只写，关闭读端

    // 读取剩余数字，筛选后传给子进程
    while (read(p[0], &n, sizeof(n)) == sizeof(n)) {
      if (n % first != 0) {  // 不能被当前质数整除的数才传递
        write(np[1], &n, sizeof(n));
      }
    }

    // 写完后关闭管道，等待子进程结束
    close(p[0]);
    close(np[1]);
    wait(0);  // 避免子进程变成僵尸进程
  }

  exit(0);
}

int main() {
  int p[2];
  pipe(p);  // 初始化第一个管道

  // 父进程：生成1-31的数字，写入第一个管道
  if (fork() == 0) {
    primes(p);  // 子进程启动筛选链
  } else {
    close(p[0]);  // 父进程只写，关闭读端

    // 写入初始数字（2到31，因为1不是质数）
    for (int i = 2; i <= 31; i++) {
      write(p[1], &i, sizeof(i));
    }

    // 写完关闭管道，等待整个筛选链结束
    close(p[1]);
    wait(0);
  }

  exit(0);
}
