#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
    int f2c[2];  
    int c2f[2];  
    char buf[1]; //缓冲区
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
        close(f2c[1]);
        close(c2f[0]);
        
        if (read(f2c[0], buf, 1) != 1) {
            fprintf(2, "child read error\n");
            exit(1);
        }
        close(f2c[0]);
        
        printf("%d: received ping from pid %d\n", getpid(), parent_pid);
        
        // 向父进程发送响应
        if (write(c2f[1], "x", 1) != 1) {
            fprintf(2, "child write error\n");
            exit(1);
        }
        close(c2f[1]);
        
        exit(0);
    } else {
        close(f2c[0]);
        close(c2f[1]);
        
        if (write(f2c[1], "x", 1) != 1) {
            fprintf(2, "parent write error\n");
            exit(1);
        }
        close(f2c[1]);
        
        if (read(c2f[0], buf, 1) != 1) {
            fprintf(2, "parent read error\n");
            exit(1);
        }
        close(c2f[0]);
        
        printf("%d: received pong from pid %d\n", getpid(), pid);

        wait(0);
        exit(0);
    }
}