# H1 — menu oficial estendido para 256 KiB

Use o mesmo cartão e a mesma configuração do último controle que iniciou com os firmwares custom e o menu oficial. Desligue o SNES e substitua somente `/sd2snes/m3nu.bin` pelo arquivo deste pacote. Preserve a cópia oficial para restaurar o controle.

| Arquivo | Versão |
| --- | --- |
| firmware.im3 | Custom já usado no controle |
| firmware.stm | Custom já usado no controle |
| m3nu.bin | H1 deste pacote |
| menu.bin | Oficial v1.11.2-br-v2.15 |
| igmenu.bin | Oficial v1.11.2-br-v2.15 |
| fpga_base.bi3 e configuração | Mesmas cópias do controle |

Tamanho do `m3nu.bin` H1: 262144 bytes. SHA-256: `b894be2dca2da060caec52fa43cf2a9e860ef739729e00374d083d7fb0cd7858`.

O H1 parte do binário oficial da tag `v1.11.2-br-v2.15`, commit `a99fe1702ffbaacfe8ae9018da8e581beb0703c4`, com 131072 bytes `FF` anexados. Todo o prefixo oficial, inclusive cabeçalho, checksum e vetores, permanece idêntico. A única variável experimental é a extensão física do arquivo.

- Se o menu abrir, confira a listagem e inicie a mesma ROM que funcionou no controle. Isso demonstra que o menu oficial consegue iniciar a partir de um arquivo de 256 KiB nessa combinação. O caminho com dados ativos em C2 continua em investigação.
- Se houver tela preta, restaure somente o `m3nu.bin` oficial e repita o boot. Se o controle iniciar, a extensão física basta para reproduzir a falha nesse par de arquivos. O próximo passo é instrumentar o streaming por setor e ler a PSRAM de volta.
- Registre separadamente tela, listagem e início da ROM, junto com qualquer mensagem visível ou padrão de LEDs.
