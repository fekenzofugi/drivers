Aqui está o passo a passo completo, do zero até o resultado final (com a correção de censurar os valores sensíveis, não os rótulos):

## 1. Verificar se o driver está compilado e instalado

No **host** (fora da VM), confirme que a compilação e a instalação do módulo já foram feitas:

```bash
cd ~/linux
make -j$(nproc)
sudo mount ../my_disk.raw ../mnt_partition
sudo make INSTALL_MOD_PATH=../mnt_partition modules_install
sudo umount ../mnt_partition
```

## 2. Compilar o programa de controle

Ainda no **host**, na pasta compartilhada:

```bash
cd ../shared_folder
gcc kernel_dlp.c -o kernel_dlp
```

## 3. Ligar a VM

```bash
qemu-system-x86_64 \
  -drive file=../my_disk.raw,format=raw,index=0,media=disk \
  -m 4G -nographic \
  -kernel ./arch/x86_64/boot/bzImage \
  -append "root=/dev/sda rw console=ttyS0 loglevel=6" \
  -fsdev local,id=fs1,path=../shared_folder,security_model=none \
  -device virtio-9p-pci,fsdev=fs1,mount_tag=shared_folder \
  --enable-kvm
```

## 4. Dentro da VM — carregar o módulo

```bash
modprobe kernel_dlp
```

## 5. Confirmar que o módulo carregou corretamente

```bash
dmesg | tail
```

Você deve ver a linha:
```
kernel_dlp: DLP inicializado!
```

## 6. Descobrir o Major Number

```bash
cat /proc/devices | grep kernel_dlp
```

Exemplo de saída: `247 kernel_dlp` (anote o número — ele pode mudar a cada boot).

## 7. Criar o arquivo de dispositivo

```bash
mknod /dev/kernel_dlp c 247 0
```
(substitua `247` pelo número que apareceu no passo anterior)

## 8. Ir até a pasta compartilhada e preparar o executável

```bash
cd /root/host_folder
chmod +x kernel_dlp
```

## 9. Escrever o dado sensível no buffer

```bash
echo "O administrador usa a senha root123 e chave 9988" > /dev/kernel_dlp
```

## 10. Ler sem filtro (estado inicial — tudo visível)

```bash
cat /dev/kernel_dlp
```

Saída esperada:
```
O administrador usa a senha root123 e chave 9988
```

## 11. Cadastrar os valores sensíveis como banidos (não os rótulos)

```bash
./kernel_dlp add "root123"
./kernel_dlp add "9988"
```

## 12. Ligar o filtro

```bash
./kernel_dlp on
```

## 13. Ler novamente — agora com censura real

```bash
cat /dev/kernel_dlp
```

Saída esperada:
```
O administrador usa a senha ****** e chave ****
```

## 14. Confirmar tudo pelos logs do Kernel

```bash
dmesg | tail
```

Deve mostrar as linhas confirmando cada ação processada dentro do Kernel:
```
kernel_dlp: DLP inicializado!
kernel_dlp: Palavra proibida adicionada: 'root123'
kernel_dlp: Palavra proibida adicionada: '9988'
kernel_dlp: Filtro LIGADO!
kernel_dlp: X bytes lidos. Filtro: ON
```

## 15. (Opcional) Demonstrar que o filtro é reversível

```bash
./kernel_dlp off
cat /dev/kernel_dlp
```

Saída esperada (volta ao texto original):
```
O administrador usa a senha root123 e chave 9988
```

## 16. (Opcional) Encerrar o teste

```bash
rmmod kernel_dlp
dmesg | tail
```

Deve mostrar:
```
kernel_dlp: DLP removido!
```

---

Esse fluxo completo (passos 9 a 15) é exatamente o que você deve gravar no vídeo, já que mostra o antes/depois da censura de forma clara e prova, pelos logs, que tudo aconteceu dentro do Kernel.