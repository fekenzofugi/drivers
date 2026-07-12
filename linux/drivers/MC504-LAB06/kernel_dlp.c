#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/ioctl.h>
#include <linux/mutex.h>

#define BUFFER_SIZE 1024
#define MAX_BANNED_WORDS 10
#define MAX_WORD_LEN 32

#define CENSOR_MAGIC 'F'
#define CMD_TOGGLE_FILTER   _IOW(CENSOR_MAGIC, 1, int)
#define CMD_ADD_BANNED_WORD _IOW(CENSOR_MAGIC, 2, char *)

// Estruturas do dispositivo
static dev_t kernel_dlp_dev;
static struct cdev kernel_dlp_cdev;

// Variáveis de estado do nosso Filtro (protegidas pelo mutex abaixo)
static char device_buffer[BUFFER_SIZE];
static int buffer_len = 0;

static char banned_words[MAX_BANNED_WORDS][MAX_WORD_LEN];
static int banned_count = 0;
static int filter_active = 0; // 0 = Desligado, 1 = Ligado

static DEFINE_MUTEX(kernel_dlp_lock);

// Função de Leitura (read)
static ssize_t kernel_dlp_read(struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
    char *temp_buf;
    int bytes_to_read;
    int i;
    int local_len;

    mutex_lock(&kernel_dlp_lock);

    if (*ppos >= buffer_len) {
        mutex_unlock(&kernel_dlp_lock);
        return 0; // EOF
    }

    local_len = buffer_len;
    bytes_to_read = min((int)size, local_len - (int)*ppos);

    // Aloca um buffer temporário para processar a censura sem alterar o original
    temp_buf = kmalloc(local_len, GFP_KERNEL);
    if (!temp_buf) {
        mutex_unlock(&kernel_dlp_lock);
        return -ENOMEM;
    }
    memcpy(temp_buf, device_buffer, local_len);

    if (filter_active) {
        for (i = 0; i < banned_count; i++) {
            char *found = temp_buf;
            int w_len = strlen(banned_words[i]);

            if (w_len == 0)
                continue;

            while ((found = strnstr(found, banned_words[i],
                                     local_len - (found - temp_buf))) != NULL) {
                memset(found, '*', w_len);
                found += w_len;
            }
        }
    }

    if (copy_to_user(buf, temp_buf + *ppos, bytes_to_read)) {
        kfree(temp_buf);
        mutex_unlock(&kernel_dlp_lock);
        return -EFAULT;
    }

    *ppos += bytes_to_read;
    kfree(temp_buf);

    pr_info("kernel_dlp: %d bytes lidos. Filtro: %s\n", bytes_to_read,
            filter_active ? "ON" : "OFF");

    mutex_unlock(&kernel_dlp_lock);
    return bytes_to_read;
}

// Função de Escrita (write)
static ssize_t kernel_dlp_write(struct file *file, const char __user *buf, size_t size, loff_t *ppos)
{
    int bytes_to_write = min((int)size, BUFFER_SIZE - 1);

    mutex_lock(&kernel_dlp_lock);

    if (copy_from_user(device_buffer, buf, bytes_to_write)) {
        mutex_unlock(&kernel_dlp_lock);
        return -EFAULT;
    }

    buffer_len = bytes_to_write;
    device_buffer[buffer_len] = '\0';

    pr_info("kernel_dlp: %d bytes escritos no buffer.\n", bytes_to_write);

    mutex_unlock(&kernel_dlp_lock);
    return bytes_to_write;
}

// Função de Configuração (ioctl)
static long kernel_dlp_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    int toggle_val;
    char temp_word[MAX_WORD_LEN];
    long copied;

    switch (cmd) {
    case CMD_TOGGLE_FILTER:
        if (copy_from_user(&toggle_val, (int __user *)arg, sizeof(int)))
            return -EFAULT;

        mutex_lock(&kernel_dlp_lock);
        filter_active = toggle_val ? 1 : 0;
        mutex_unlock(&kernel_dlp_lock);

        pr_info("kernel_dlp: Filtro %s!\n", filter_active ? "LIGADO" : "DESLIGADO");
        break;

    case CMD_ADD_BANNED_WORD:
        mutex_lock(&kernel_dlp_lock);

        if (banned_count >= MAX_BANNED_WORDS) {
            mutex_unlock(&kernel_dlp_lock);
            return -ENOSPC;
        }

        copied = strncpy_from_user(temp_word, (char __user *)arg, MAX_WORD_LEN - 1);
        if (copied < 0) {
            mutex_unlock(&kernel_dlp_lock);
            return -EFAULT;
        }
        temp_word[copied] = '\0'; 

        temp_word[strcspn(temp_word, "\n")] = '\0';

        strscpy(banned_words[banned_count], temp_word, MAX_WORD_LEN);
        banned_count++;

        mutex_unlock(&kernel_dlp_lock);
        pr_info("kernel_dlp: Palavra proibida adicionada: '%s'\n", temp_word);
        break;

    default:
        return -ENOTTY;
    }
    return 0;
}

static struct file_operations kernel_dlp_fops = {
    .read = kernel_dlp_read,
    .write = kernel_dlp_write,
    .unlocked_ioctl = kernel_dlp_ioctl,
};

static int __init kernel_dlp_init(void)
{
    int ret = alloc_chrdev_region(&kernel_dlp_dev, 0, 1, "kernel_dlp");
    if (ret) {
        pr_err("kernel_dlp: falha ao alocar device number\n");
        return ret;
    }

    cdev_init(&kernel_dlp_cdev, &kernel_dlp_fops);
    ret = cdev_add(&kernel_dlp_cdev, kernel_dlp_dev, 1);
    if (ret) {
        pr_err("kernel_dlp: falha ao registrar char device\n");
        unregister_chrdev_region(kernel_dlp_dev, 1);
        return ret;
    }

    pr_info("kernel_dlp: DLP inicializado!\n");
    return 0;
}

static void __exit kernel_dlp_exit(void)
{
    cdev_del(&kernel_dlp_cdev);
    unregister_chrdev_region(kernel_dlp_dev, 1);
    pr_info("kernel_dlp: DLP removido!\n");
}

module_init(kernel_dlp_init);
module_exit(kernel_dlp_exit);
MODULE_AUTHOR("Seu Nome");
MODULE_DESCRIPTION("Lab 06 - Kernel DLP (Data Loss Prevention) char driver");
MODULE_LICENSE("GPL");