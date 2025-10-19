#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64 sys_exit(void) {
  int n;
  if (argint(0, &n) < 0) return -1;
  exit(n);
  return 0;  // not reached
}

uint64 sys_getpid(void) { return myproc()->pid; }

uint64 sys_fork(void) { return fork(); }

uint64 sys_wait(void) {
  uint64 p;
  int flags;
  if (argaddr(0, &p) < 0) return -1;
  if (argint(1, &flags) < 0) return -1;
  return wait(p, flags);
}

uint64 sys_sbrk(void) {
  int addr;
  int n;

  if (argint(0, &n) < 0) return -1;
  addr = myproc()->sz;
  if (growproc(n) < 0) return -1;
  return addr;
}

uint64 sys_sleep(void) {
  int n;
  uint ticks0;

  if (argint(0, &n) < 0) return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (myproc()->killed) {
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64 sys_kill(void) {
  int pid;

  if (argint(0, &pid) < 0) return -1;
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64 sys_uptime(void) {
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64 sys_rename(void) {
  char name[16];
  int len = argstr(0, name, MAXPATH);
  if (len < 0) {
    return -1;
  }
  struct proc *p = myproc();
  memmove(p->name, name, len);
  p->name[len] = '\0';
  return 0;
}

//new added
extern struct proc proc[NPROC];
uint64
sys_yield(void)
{
  struct proc *p = myproc();
  struct proc *next_proc;
  
  uint64 start_addr = (uint64)&p->context;
  uint64 end_addr = start_addr + sizeof(struct context);
  printf("Save the context of the process to the memory region from address %p to %p\n", 
         start_addr, end_addr);
  
  // 打印当前进程pid和用户态pc值
  printf("Current running process pid is %d and user pc is %p\n", 
         p->pid, p->trapframe->epc);
  
  // 寻找下一个RUNNABLE进程
  int found = 0;
  for (next_proc = proc; next_proc < &proc[NPROC]; next_proc++) {
    acquire(&next_proc->lock);
    if (next_proc != p && next_proc->state == RUNNABLE) {
      // 打印下一个进程信息
      printf("Next runnable process pid is %d and user pc is %p\n", 
             next_proc->pid, next_proc->trapframe->epc);
      found = 1;
      release(&next_proc->lock);
      break;
    }
    release(&next_proc->lock);
  }
  
  if (!found) {
    printf("Next runnable process pid is -1 and user pc is 0x0\n");
  }
  
  // 调用现有的yield函数让出CPU
  yield();
  return 0;
}