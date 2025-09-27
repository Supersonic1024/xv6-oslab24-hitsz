#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
    int f2c[2];  // 父进程到子进程的管道
    int c2f[2];  // 子进程到父进程的管道
    char buf[1]; // 传输数据的缓冲区
    int parent_pid = getpid();
    int pid;
    
    // 创建两个管道
    if (pipe(f2c) < 0 || pipe(c2f) < 0) {
        fprintf(2, "pipe creation failed\n");
        exit(1);
    }
    
    pid = fork();
    if (pid < 0) {
        fprintf(2, "fork failed\n");
        exit(1);
    }
    
    if (pid == 0) {
        // ========== 子进程代码 ==========
        // 关闭不需要的文件描述符
        close(f2c[1]);  // 关闭父到子管道的写端（子进程只读）
        close(c2f[0]);  // 关闭子到父管道的读端（子进程只写）
        
        // 从父进程读取数据（阻塞等待）
        if (read(f2c[0], buf, 1) != 1) {
            fprintf(2, "child read error\n");
            exit(1);
        }
        // 读取完成后关闭读端
        close(f2c[0]);
        
        // 打印接收消息
        printf("%d: received ping from pid %d\n", getpid(), parent_pid);
        
        // 向父进程发送响应
        if (write(c2f[1], "x", 1) != 1) {
            fprintf(2, "child write error\n");
            exit(1);
        }
        // 写入完成后关闭写端
        close(c2f[1]);
        
        exit(0);
    } else {
        // ========== 父进程代码 ==========
        // 关闭不需要的文件描述符
        close(f2c[0]);  // 关闭父到子管道的读端（父进程只写）
        close(c2f[1]);  // 关闭子到父管道的写端（父进程只读）
        
        // 向子进程发送数据
        if (write(f2c[1], "x", 1) != 1) {
            fprintf(2, "parent write error\n");
            exit(1);
        }
        // 写入完成后关闭写端，让子进程知道数据发送完毕
        close(f2c[1]);
        
        // 等待子进程的响应（阻塞等待）
        if (read(c2f[0], buf, 1) != 1) {
            fprintf(2, "parent read error\n");
            exit(1);
        }
        // 读取完成后关闭读端
        close(c2f[0]);
        
        // 打印接收消息
        printf("%d: received pong from pid %d\n", getpid(), pid);
        
        // 等待子进程结束
        wait(0);
        exit(0);
    }
}