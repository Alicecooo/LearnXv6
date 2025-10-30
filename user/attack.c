#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"



int
main(int argc, char *argv[])
{
  // Your code here.
  for(int i = 0 ;i< 1000;i++){
  char * data = sbrk(32);
  printf("%s", &data[0]);
  }
  exit(1);
}
