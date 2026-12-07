# WORK-R03 · Teste físico da v3.0.1

1. Preserve o cartão de trabalho. No cartão secundário, extraia o [pacote oficial v3.0.1](https://github.com/ludufre/sd2snes/releases/tag/v3.0.1). Use uma ROM de teste do proprietário que já tenha iniciado no cartucho. Registre boot a frio, listagem, abertura da ROM e retorno ao menu. Esse é o controle.
2. Se o controle oficial passar, aplique a pasta sd2snes deste pacote por cima da cópia oficial no cartão secundário e mantenha os demais arquivos oficiais da mesma versão. Aqui, firmware IM3/STM, overlays correspondentes, menus e módulos entram como um único conjunto. Ele reutiliza os bitstreams principais da release. Preserve uma cópia limpa do controle. Evite Library, migração de sidecars e cartão de produção.
3. Repita a mesma sequência. Registre se surge uma imagem, em que ponto o browser responde, se a ROM inicia e se o retorno ao menu funciona. Se um item falhar, repita com a cópia oficial.
4. Para restaurar, desligue o SNES e volte ao conjunto oficial inteiro no cartão secundário ou ao cartão de trabalho preservado. Ligue novamente e confira o boot do conjunto conhecido. A memória flash MCU pode ter sido atualizada durante o teste. Confirme que o firmware anterior voltou a carregar antes de iniciar outro experimento.

O rebuild de menu tem bytes diferentes da release em C3–C4. O teste avalia a baseline compilada como conjunto e não isola alterações individuais. O H1 da LV-BOOT-01 continua sendo o experimento de uma variável para o Stage 8.
