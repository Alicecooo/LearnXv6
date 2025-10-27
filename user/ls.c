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

  // 解析 -exec：找到后，其后所有参数均为命令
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
    // 执行 -exec 命令（核心修复部分）
    if (exec_cmd != 0 && exec_argc > 0) {
      int pid = fork();
      if (pid == 0) {
        // 1. 构建参数列表：命令 + 原有参数 + 目标文件路径 + NULL（必须以NULL结尾）
        char *args[exec_argc + 2];  // +2 用于目标文件和NULL
        for (int i = 0; i < exec_argc; i++) {
          args[i] = exec_cmd[i];
        }
        args[exec_argc] = path;     // 确保传递正确的文件路径
        args[exec_argc + 1] = 0;    // 必须以NULL终止（系统调用要求）

        // 2. 执行命令，若失败则明确报错
        if (exec(args[0], args) < 0) {
          fprintf(2, "find: exec failed for %s: %s\n", path, args[0]);
          exit(1);
        }
      } else if (pid > 0) {
        // 3. 父进程等待子进程结束，确保命令执行完成
        int status;
        wait(&status);
        // 检查子进程是否正常退出
        if (status != 0) {
          fprintf(2, "find: command exited with status %d for %s\n", status, path);
        }
      } else {
        fprintf(2, "find: fork failed\n");
      }
    }
    printf("%s\n", path);
  }

  // 目录递归逻辑（保持不变）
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

      if ((de.name[0] == '.' && de.name[1] == '\0') || 
          (de.name[0] == '.' && de.name[1] == '.' && de.name[2] == '\0')) {
        continue;
      }

      int len = 0;
      while (len < DIRSIZ && de.name[len] != '\0') len++;
      int tlen = flen + 1 + len + 1;
      if (tlen > 512) {
        fprintf(2, "find: path too long: %s/...\n", path);
        continue;
      }

      memmove(buff, path, flen);
      buff[flen] = '/';
      memmove(buff + flen + 1, de.name, len);
      buff[flen + 1 + len] = '\0';

      find(buff, target, exec_cmd, exec_argc);
    }
    close(fd);
  }
}

char* fmtname(char *path, char* buf) {
  char* p;
  for (p = path + strlen(path); p >= path && *p != '/'; p--);
  p++;
  int i;
  for (i = 0; i < DIRSIZ && p[i] != '\0'; i++) {
    buf[i] = p[i];
  }
  buf[i] = '\0';
  return buf;
}