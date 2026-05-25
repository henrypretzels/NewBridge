# NewBridge
Repositório dedicado ao desenvolvimento do Project NewBridge: um gateway industrial de baixo custo baseado na plataforma Raspberry Pi Zero 2W.

## Como Compilar o Projeto

Este projeto utiliza o Yocto Project (Scarthgap) para gerar uma imagem Linux customizada e otimizada.

### Pré-requisitos
*   Um sistema Linux (Ubuntu 22.04+ recomendado).
*   Espaço em disco suficiente (aprox. 50GB+ recomendado).
*   Pacotes essenciais do Yocto instalados no host.

### Instruções de Build

1.  **Configurar o ambiente do shell:**
    No diretório raiz do projeto, execute o comando para carregar as variáveis de ambiente:
    ```bash
    source layers/openembedded-core/oe-init-build-env build
    ```

2.  **Iniciar a compilação:**
    Após configurar o ambiente, utilize o BitBake para compilar a imagem base:
    ```bash
    bitbake core-image-minimal
    ```
    *Nota: A primeira compilação pode levar várias horas dependendo do seu hardware. Compilações subsequentes serão muito mais rápidas devido ao cache (sstate-cache).*

3.  **Localizar a imagem final:**
    Após o término do processo, os arquivos para gravação no SD Card estarão disponíveis em:
    `build/tmp/deploy/images/raspberrypi0-2w-64/`
    Recomenda-se utilizar o arquivo com extensão `.wic.bz2`.

### Observações de Hardware
A configuração atual está otimizada para o **Raspberry Pi Zero 2W** e configurada para ser compilada em máquinas com hardware modesto (ex: i3 Ivy Bridge), limitando o número de threads paralelas para evitar travamentos do host.
