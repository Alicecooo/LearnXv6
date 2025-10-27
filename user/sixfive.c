#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"


void parse_file(const char* filename, int* result, int* result_idx);

int 
main(int argc,char* argv[]){
  
  
  if(argc < 2 ){
  fprintf(2, "sixfive [file]\n");
  exit(1);
  }

          
    int result[100];      
    int result_idx = 0;  

    
     for (int i = 1; i < argc; i++) {
        parse_file(argv[i], result, &result_idx);
    }



    for (int i = 0; i < result_idx; i++) {
        int val = result[i];
        if (val % 5 == 0 || val % 6 == 0) {
            printf("%d\n", val);  
        }
    }

    exit(0);
}


void parse_file(const char* filename, int* result, int *result_idx) {
  
  int fd = open(filename,O_RDONLY);
   if (fd == -1) {
    fprintf(2,"open failed"); 
    return;
   }

  struct stat sta;
  fstat(fd,&sta);
  int size = sta.size;

  char buff[size];

  int n = read(fd,buff,size);
  if (n  < 0) {
        fprintf(2,"read failed"); 
        close(fd);
        exit(1);
  }
  close(fd);

  
  int num = 0;          
  int flag = 0;  
  
    
    for (int a = 0; a < size; a++) {
        char b = buff[a];

        switch (b) {
            // 数字字符：累积到当前数字
            case '0': case '1': case '2': case '3': case '4':
            case '5': case '6': case '7': case '8': case '9':
                num = num * 10 + (b - '0');  // 字符转数字并累积
                flag = 1;  // 标记正在解析数字
                break;

        
            case '-': case '\r': case '\t': case '\n': case '.': case '/': case ',':
                if (flag == 1) {
                    if (*result_idx < 100) {
                        result[(*result_idx)++] = num;
                    }
                    num = 0;   // 重置当前数字
                    flag = 0;  // 重置解析状态
                }
                break;

            default:
                break;
        }
    }
     if (flag == 1 && *result_idx < 100) {
        result[(*result_idx)++] = num;
    }
}

