# Project NewBridge - Handover Document

Este documento resume o estado atual do desenvolvimento do Gateway IoT Industrial (TCC) para facilitar a continuidade do trabalho em outras interfaces (como o Gemini Web).

## 🚀 Estado Atual do Projeto
O sistema está configurado para a **Raspberry Pi Zero 2W** usando Yocto **Scarthgap**.

### ✅ Implementações Concluídas:
1.  **Otimização de Hardware Host**: Configurado no `local.conf` para rodar em um i3 Ivy Bridge (2 threads), evitando travamentos durante o build.
2.  **Suporte a Teclado USB**: Configurado via `usb-host.cfg` no kernel (DWC2 em modo host).
3.  **Conectividade Wi-Fi**: 
    *   Firmware `bcm43439` incluído.
    *   Credenciais configuradas em `meta-newbridge` (SSID: `Henrique_int`).
4.  **IP Estático**: Configurado para `192.168.1.50` para facilitar o primeiro acesso via SSH.
5.  **Acesso Remoto**: SSH (OpenSSH) habilitado com `debug-tweaks` (login root sem senha).

---

## 📂 Arquivos Críticos para Referência
Ao iniciar uma nova conversa com uma IA, forneça o conteúdo destes arquivos:

1.  **`build/conf/local.conf`**: Contém a stack de software (`IMAGE_INSTALL`) e variáveis de build.
2.  **`layers/meta-newbridge/recipes-core/init-ifupdown/init-ifupdown-1.0/interfaces`**: Onde reside a configuração de IP estático.
3.  **`layers/meta-newbridge/recipes-connectivity/wpa-supplicant/files/wpa_supplicant.conf-sane`**: Contém as credenciais do Wi-Fi.
4.  **`layers/meta-newbridge/recipes-kernel/linux/files/usb-host.cfg`**: Configurações do kernel para o barramento USB.

---

## 🛠️ Próximos Passos (O que fazer agora)

1.  **Executar o Build**:
    ```bash
    source layers/openembedded-core/oe-init-build-env build
    bitbake core-image-minimal
    ```
2.  **Validar Conectividade**:
    *   Gravar a imagem no SD Card.
    *   Tentar `ssh root@192.168.1.50`.
3.  **Desenvolver o Gateway**:
    *   Criar uma receita em `meta-newbridge/recipes-apps/newbridge-app`.
    *   Escrever o script Python para ler o sensor (via `libmodbus` ou GPIO).
    *   Publicar os dados no broker MQTT (`python3-paho-mqtt`).
4.  **Trabalhos Futuros (Sugestão do Orientador)**:
    *   Pesquisar integração com **RAUC** para atualizações OTA.
    *   Mover configurações de rede para uma partição de dados persistente.

---

## 💡 Dica para o Gemini Web
Para retomar o projeto, copie e cole a seguinte mensagem inicial:
> "Estou desenvolvendo um gateway industrial no Yocto para a RPi Zero 2W. O projeto já tem suporte a USB Host, Wi-Fi com IP estático (192.168.1.50) e SSH. O objetivo atual é implementar a leitura de um sensor e enviar via MQTT. Aqui está o meu local.conf atual: [COLE O CONTEÚDO DO LOCAL.CONF AQUI]"

---
*Documento gerado em 01/06/2026 pelo Gemini CLI.*
