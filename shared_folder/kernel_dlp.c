#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define CENSOR_MAGIC 'F'
#define CMD_TOGGLE_FILTER _IOW(CENSOR_MAGIC, 1, int)
#define CMD_ADD_BANNED_WORD _IOW(CENSOR_MAGIC, 2, char *)

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Uso: %s <comando> [argumento]\n", argv[0]);
        printf("Comandos:\n");
        printf("  on          - Liga o filtro\n");
        printf("  off         - Desliga o filtro\n");
        printf("  add <termo> - Adiciona palavra proibida\n");
        return -1;
    }

    int fd = open("/dev/kernel_dlp", O_RDWR);
    if (fd < 0) {
        perror("Erro ao abrir /dev/kernel_dlp. (Voce rodou o mknod?)");
        return -1;
    }

    if (strcmp(argv[1], "on") == 0) {
        int val = 1;
        if (ioctl(fd, CMD_TOGGLE_FILTER, &val) < 0) {
            perror("Erro no ioctl (on)");
        } else {
            printf("Filtro ativado!\n");
        }
    }
    else if (strcmp(argv[1], "off") == 0) {
        int val = 0;
        if (ioctl(fd, CMD_TOGGLE_FILTER, &val) < 0) {
            perror("Erro no ioctl (off)");
        } else {
            printf("Filtro desativado!\n");
        }
    }
    else if (strcmp(argv[1], "add") == 0 && argc == 3) {
        if (ioctl(fd, CMD_ADD_BANNED_WORD, argv[2]) < 0) {
            perror("Erro no ioctl (add)");
        } else {
            printf("Palavra '%s' adicionada a lista!\n", argv[2]);
        }
    }
    else {
        printf("Comando invalido.\n");
    }

    close(fd);
    return 0;
}