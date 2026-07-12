#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>

#define KERNEL_BUF_SIZE 256

static char kernel_secret_note[KERNEL_BUF_SIZE] = "Mensagem inicial padrao do Kernel!";

// número 472 mapeado como 'clipboard'
SYSCALL_DEFINE3(clipboard, char __user *, user_buf, unsigned long, unused, unsigned long, op)
{
    // OPERAÇÃO 1: SET (Modo Usuário -> Grava na variável global do Kernel)
    if (op == 1) {
        if (!user_buf)
            return -EFAULT;

        // Copia a string do usuário para o buffer do kernel 
        if (copy_from_user(kernel_secret_note, user_buf, KERNEL_BUF_SIZE - 1)) {
            return -EFAULT;
        }
        
        kernel_secret_note[KERNEL_BUF_SIZE - 1] = '\0'; // Garante terminação da string
        pr_info("[Kernel Note] Texto salvo com sucesso!\n");
        return 0;
    }

    // OPERAÇÃO 2: GET (Variável do Kernel -> Copia para o buffer do Usuário)
    if (op == 2) {
        if (!user_buf)
            return -EFAULT;

        // Copia o conteúdo armazenado no kernel de volta para o usuário
        if (copy_to_user(user_buf, kernel_secret_note, KERNEL_BUF_SIZE)) {
            return -EFAULT;
        }
        
        pr_info("[Kernel Note] Texto recuperado com sucesso!\n");
        return 0;
    }

    return -EINVAL; 
}
