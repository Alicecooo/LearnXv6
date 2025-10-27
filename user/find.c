#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"

char* fmtname(char *path, char* buf);
void find(char* path, char* target[], char**exec_cmd, int exec_argc);


int main(int argc, char* argv[]) {
  if (argc < 3) {
    fprintf(2, "error:find <路径> <目标文件名>\n");
    exit(1);
  }

  char**exec_cmd = 0;
  int exec_argc = 0;

  for (int i = 3; i < argc; i++) {
    if (strcmp(argv[i], "-exec") == 0) {
      if (i + 1 >= argc) {
        fprintf(2, "error: -exec needs command\n");
        exit(1);
      }
      exec_cmd = &argv[i + 1];
      exec_argc = argc - (i + 1);
      break;
    }
  }

  find(argv[1], argv, exec_cmd, exec_argc);
  exit(0);
}

void find(char* path, char* target[], char**exec_cmd, int exec_argc) {
  struct stat st;

  if (stat(path, &st) < 0) {
    fprintf(2, "find: cannot stat %s\n", path);
    return;
  }

  char name[DIRSIZ + 1];
  fmtname(path, name);
  if (strcmp(name, target[2]) == 0) {  
    
    if (exec_cmd != 0 && exec_argc > 0) {
      int pid = fork();
      if (pid == 0) {
        
        //"grep", "hello", "./test.txt", 0
        char *args[exec_argc + 2];
        for (int i = 0; i < exec_argc; i++) {
          args[i] = exec_cmd[i];
        }
        args[exec_argc] = path;  
        args[exec_argc + 1] = 0;

      
        if (exec(args[0], args) < 0) {
          fprintf(2, "find: exec failed: %s %s\n", args[0], path);
          exit(1);
        }
      } else if (pid > 0) {

        wait(0);
      } else {
        fprintf(2, "find: fork failed\n");
      }
    }
    printf("%s\n", path);  
  }


  if (st.type == T_DIR) {
    int fd;
    struct dirent de;
    char buff[512];
    int flen = strlen(path);

    if ((fd = open(path, O_RDONLY)) < 0) {
      fprintf(2, "find: cannot open directory %s\n", path);
      return;
    }

    while (read(fd, &de, sizeof(de)) == sizeof(de)) {
      if (de.inum == 0) continue;

      // 跳过 . 和 ..，避免无限递归
      if ((de.name[0] == '.' && de.name[1] == '\0') || 
          (de.name[0] == '.' && de.name[1] == '.' && de.name[2] == '\0')) {
        continue;
      }

      // 拼接子路径（确保路径正确，否则无法访问子文件）
      int len = 0;
      while (len < DIRSIZ && de.name[len] != '\0') len++;
      if (flen + 1 + len + 1 > sizeof(buff)) {
        fprintf(2, "find: path too long: %s\n", path);
        continue;
      }
      // 使用 memmove 更安全地拼接路径
      memmove(buff, path, flen);
      buff[flen] = '/';
      memmove(buff + flen + 1, de.name, len);
      buff[flen + 1 + len] = '\0';

      // 递归查找子目录中的文件
      find(buff, target, exec_cmd, exec_argc);
    }
    close(fd);
  }
}

// 从路径中提取文件名（确保正确匹配目标文件名）
char* fmtname(char *path, char* buf) {
  char* p;
  // 找到最后一个 '/'，提取文件名（如 "./a/b.txt" -> "b.txt"）
  for (p = path + strlen(path); p >= path && *p != '/'; p--);
  p++;
  // 复制文件名（限制长度为 DIRSIZ，避免溢出）
  int i;
  for (i = 0; i < DIRSIZ && p[i] != '\0'; i++) {
    buf[i] = p[i];
  }
  buf[i] = '\0';
  return buf;
}