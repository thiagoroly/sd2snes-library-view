# WORK-R03 · Recuperação e baseline limpa v3.0.1

**Estado proposto: AWAITING_HARDWARE.** Recuperação publicada e build concluído. O pacote ainda aguarda execução física no FXPAK Pro.

## Recuperação

O commit [4110717a](https://github.com/thiagoroly/sd2snes-library-view/commit/4110717a8d47b0e98b7e6e3d592b669cfe9273c4) importa os relatórios [LV-BOOT-01](LV-BOOT-01.md) e [LV-BOOT-02](LV-BOOT-02.md), suas missões, mapas, resultados dos testes, hashes, scripts, H1 original e guias operacionais sanitizados do checkout anterior. O artefato H1 preserva SHA-256 `b894be2dca2da060caec52fa43cf2a9e860ef739729e00374d083d7fb0cd7858` para o m3nu.bin contido nele. O commit é descendente de `142a2fb30c26e71699425c11ad4908935ef92bb8`, que já continha os relatórios dos demais agentes. INBOX e documentos da coordenação foram preservados.

## Build

Worktree isolada e detached em [v3.0.1 / 3f61965fcf2ba3dd934c91750264dbacec7ab8fd](https://github.com/ludufre/sd2snes/commit/3f61965fcf2ba3dd934c91750264dbacec7ab8fd). Nenhum arquivo rastreado do upstream mudou. Debian 13, host GCC 14.2.0, Make 4.4.1, Python 3.12.16, GNU awk 5.4.0, snescom/sneslink 1.8.1.1 e Arm GNU 13.3.Rel1 (GCC 13.3.1). GCC 10.3 falhou por nomes de objetos newlib, opção do linker indisponível e pelo verificador de referências do overlay 5. GCC 13.3 passou com os verificadores ativos.

Reprodução na raiz da worktree, com as ferramentas acima no PATH e ZIP oficial v3.0.1 disponível:

```sh
make -C utils
make -C src/utils
make -C snes -j1
python3 /caminho/extract-cfgware.py /caminho/release-v3.0.1.zip /tmp/work-r03-mini.zx0
for target in mk3 mk3-stm32; do
  mkdir -p "src/obj-$target"
  utils/bin2c /tmp/work-r03-mini.zx0 cfgware > "src/obj-$target/cfgware.h"
  make -C src CONFIG="config-$target" -o "obj-$target/cfgware.h" -j4
done
```

O ZIP oficial tem SHA-256 `be4befb7285d021d385e75fe439a511d3021b8536190b47b26dfae63a63e6478`. Sem Quartus, a configuração mini MK3 de boot vem do bloco ZX0 comum de 22588 bytes nos IM3 e STM da própria release. O [script de extração](../../evidence/WORK-R03/extract-cfgware.py) confere as duas cópias e o hash antes de gerar o cabeçalho usado pelo Makefile. As FPGAs de jogo e o FPGA base são dependências da release, sem síntese nova. O build cobre a baseline SNES e MCU de ambos os MK3 e seus overlays/módulos. Não é um rebuild integral de release que inclua Mk.II e FPGA.

## Evidência binária

| Arquivo | Build (bytes) | Release (bytes) | Resultado |
| --- | ---: | ---: | --- |
| menu.bin e m3nu.bin | 458752 | 458752 | O par do rebuild é idêntico. Contra a release, 9581 bytes diferem, todos em C3–C4, offsets 0x3FF00–0x4FEAF. |
| igmenu.bin | 58005 | 58005 | Idêntico |
| onboarding.bin | 1048576 | 1048576 | Idêntico |
| firmware.im3 | 164480 | 164852 | Diferente |
| firmware.stm | 164932 | 165376 | Diferente |
| lang/ja e lang/zh | Ver manifesto | Ver manifesto | As quatro saídas de idioma são idênticas. |

A imagem oficial contém bytes adicionais onde a local difere. A origem exata da diferença de empacotamento de menu permanece em aberto. O manifesto registra todos os hashes e os tamanhos. Os testes de link, cabeçalho do SNES, hook, espaço de módulo e verificação dos overlays passaram. Verifiquei também o pareamento pelo CRC de cada MCU e a integridade dos cinco overlays de cada variante dentro do ZIP. A simulação FPGA e os testes físicos não foram executados.

[Manifesto TSV](../../evidence/WORK-R03/artifacts.tsv) · [Log LPC](../../evidence/WORK-R03/build-mk3.log) · [Log STM32](../../evidence/WORK-R03/build-mk3-stm32.log) · [Link SNES](../../evidence/WORK-R03/link.log) · [Checagens SNES](../../evidence/WORK-R03/snes-checks.txt)

## Pacote e hardware

[WORK-R03-MK3-v3.0.1.zip](https://chatgpt.com/library?file_id=libfile_63e00ead8c0c8191a9062f239ffd5602&account_id=personal) · 1171703 bytes · SHA-256 `5511d57e8b6e36593ec54dd0f6ca39681ab83adf2096d21921f0dc607a5356a7`.

Use um cartão secundário. Primeiro teste o pacote íntegro oficial 3.0.1. Com o controle passando, aplique a pasta sd2snes do ZIP compilado por cima de uma cópia intacta da release no mesmo cartão de teste. Mantenha MCU, overlays e menus do rebuild como conjunto. Registre boot a frio, listagem, início da mesma ROM e retorno. Restaure o conjunto oficial ou o cartão anterior, desligando o console entre trocas. O [procedimento](../../evidence/WORK-R03/TESTE-R03.md) também está no ZIP. O H1 continua independente e só deve usar a configuração de controle especificada na LV-BOOT-01.

Nenhum merge, migração ou alteração à Library View.
