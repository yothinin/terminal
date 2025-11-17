#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pty.h>
#include <utmp.h>
#include <fcntl.h>
#include <sys/select.h>

int main() {
    int master_fd;
    pid_t pid = forkpty(&master_fd, NULL, NULL, NULL);
    if(pid == 0) {
        // child: run bash
        execlp("bash", "bash", "--norc", "--noprofile", NULL);
        perror("execlp failed");
        exit(1);
    }

    // parent: terminal loop
    // ตั้ง master_fd เป็น non-blocking
    int flags = fcntl(master_fd, F_GETFL, 0);
    fcntl(master_fd, F_SETFL, flags | O_NONBLOCK);

    char buf[512];
    fd_set readfds;
    while(1) {
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(master_fd, &readfds);

        int maxfd = (STDIN_FILENO > master_fd ? STDIN_FILENO : master_fd) + 1;
        if(select(maxfd, &readfds, NULL, NULL, NULL) < 0) {
            perror("select");
            break;
        }

        // อ่านจาก keyboard → ส่งไป shell
        if(FD_ISSET(STDIN_FILENO, &readfds)) {
            int n = read(STDIN_FILENO, buf, sizeof(buf));
            if(n > 0) write(master_fd, buf, n);
        }

        // อ่านจาก shell → แสดงบน terminal
        if(FD_ISSET(master_fd, &readfds)) {
            int n = read(master_fd, buf, sizeof(buf));
            if(n > 0) write(STDOUT_FILENO, buf, n);
        }
    }

    return 0;
}
