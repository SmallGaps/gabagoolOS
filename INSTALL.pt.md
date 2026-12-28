[English](INSTALL.md)

# Como instalar o GabagoolOS no HiBy R1

Cerca de dez minutos. Você precisa do R1, do cabo USB dele, de um computador e
dos dois arquivos da [versão mais recente](https://github.com/SmallGaps/gabagoolOS/releases/latest):

- `GabagoolOS-<version>-HiBy-R1.zip`: o player. Ele fica no seu cartão SD.
- `GabagoolOS-<version>-boot-menu.upt`: o menu de inicialização. Você instala
  uma vez só, com o atualizador da própria HiBy.

Funciona em R1 com firmware HiBy 1.6 e 2.0, inclusive nas unidades mais novas
que já vêm com a 2.0.

## Antes de começar

1. Carregue o R1 até pelo menos 50%.
2. Faça backup do seu cartão SD.
3. Baixe o firmware oficial do R1 na central de ajuda da HiBy
   (https://store.hiby.com/apps/help-center) e guarde em um lugar seguro. É o
   seu caminho de volta ao firmware original.

## 1. Coloque o GabagoolOS no cartão

O zip traz uma pasta chamada `.rockbox`. O nome dela começa com um ponto, então o
computador a esconde. É a parte que o pessoal mais deixa passar.

1. Descompacte o zip. Você vai ver `START HERE.txt` e, quando os arquivos
   ocultos aparecerem, a pasta `.rockbox`.
2. Mostre os arquivos ocultos:
   - **Mac:** no Finder, pressione Cmd + Shift + . (a tecla do ponto).
   - **Windows 11:** Explorador de Arquivos > Exibir > Mostrar > Itens ocultos.
   - **Windows 10:** Explorador de Arquivos > Exibir > marque Itens ocultos.
   - **Linux e Chromebook:** pressione Ctrl + H no app Arquivos.
3. Copie `.rockbox` para a **raiz do cartão**, não dentro de outra pasta.
   - **É uma atualização, não a primeira instalação?** Mescle em vez de
     substituir, para manter seus ajustes e jogos salvos. No Mac, segure
     **Option** enquanto arrasta `.rockbox` para o cartão e escolha **Mesclar**.
     No Windows, escolha **Substituir os arquivos no destino** (o Windows mescla
     as pastas).
4. Ejete o cartão no computador antes de desconectar o cabo.

Se `.rockbox` acabou ficando uma pasta abaixo do lugar certo, os menus de
inicialização mais novos a encontram e a movem sozinhos para a raiz do cartão.
Nada é apagado.

## 2. Instale o menu de inicialização (uma vez só)

1. Tire qualquer outro arquivo `.upt` da raiz do cartão.
2. Copie `GabagoolOS-<version>-boot-menu.upt` para a raiz do cartão e renomeie
   para **`r1.upt`**. O atualizador da HiBy só procura esse nome.
3. Ejete o cartão, desconecte o cabo e ligue o R1.
4. No player da HiBy: **System > Firmware update > Via SD card** (Sistema >
   Atualização de firmware > Pelo cartão SD). Confirme e não mexa até ele
   reiniciar.
5. Depois, apague `r1.upt` do cartão.

O menu de inicialização é o próprio firmware 2.0 da HiBy com um pequeno menu a
mais. Se o seu R1 estava na 1.6, o player da HiBy dele também passa para a 2.0.
Isso é normal.

Pronto. Agora o R1 inicia no GabagoolOS. Para abrir o player da HiBy, **segure
Diminuir volume enquanto liga o aparelho**.

## Para atualizar depois

Conecte-se ao Wi-Fi e vá em **Ajustes > Atualização de software > Verificar
atualizações**. O player baixa a atualização, verifica e pede para reiniciar.
Seus ajustes, músicas, playlists e jogos salvos nunca são mexidos. **Versão
anterior**, na mesma tela, leva você de volta.

## Se você vem de outro firmware personalizado

1. Se o cartão já tem uma pasta `.rockbox` desse firmware (o Rockbox puro e os
   firmwares baseados nele usam uma), renomeie a pasta antes, por exemplo para
   `.rockbox-old`, para as duas não se misturarem. Firmwares que guardam os
   arquivos em pastas próprias podem ficar como estão.
2. Depois siga os passos 1 e 2 acima. Instalar o nosso menu de inicialização
   substitui o do outro firmware.

Você pode apagar as pastas antigas depois, se quiser o espaço de volta.

## Voltar ao firmware original

1. Copie o arquivo oficial do firmware da HiBy para a raiz do cartão com o nome
   `r1.upt` (antes, tire qualquer outro `.upt`).
2. Segure Diminuir volume enquanto liga o R1, escolha **HiBy Player** e depois
   **System > Firmware update > Via SD card**.
3. Isso remove o menu de inicialização. Apague a pasta `.rockbox` se quiser o
   espaço de volta. Suas músicas nunca são mexidas.

## Se algo der errado

- **"GabagoolOS isn't on this card"** (o GabagoolOS não está neste cartão): o R1
  não encontra `.rockbox` na raiz do cartão. Copie a pasta para lá (passo 1, com
  os arquivos ocultos aparecendo).
- **"GabagoolOS couldn't start"** (o GabagoolOS não conseguiu iniciar): os
  arquivos estão lá, mas corrompidos, muitas vezes por uma cópia que não
  terminou. Copie uma `.rockbox` nova do zip, substituindo a antiga, e ligue o R1
  de novo.
- **"Cannot boot Rockbox!"**: o mesmo que o primeiro, em um menu de
  inicialização mais antigo.
- Aperte qualquer botão nessas telas para abrir o menu de inicialização. De lá, o
  HiBy Player sempre funciona.
- **Qualquer outra coisa:** no GabagoolOS, **Ajustes > Sistema > Relatos de
  erros > Criar um relatório de erro**, depois mande para a gente o arquivo
  `gabagool-report-….txt`, que fica na raiz do cartão, em uma
  [issue no GitHub](https://github.com/SmallGaps/gabagoolOS/issues) ou no
  [r/GabagoolOS](https://www.reddit.com/r/GabagoolOS/).

## Cuide do seu cartão (Look after your card)

- Sempre ejete o cartão no computador antes de desconectar o cabo.
- Desligue o R1 pelo GabagoolOS (segure o botão liga/desliga e desligue) em vez
  de deixar a bateria acabar.
- Se o GabagoolOS mostrar **"Seu cartão SD precisa de uma verificação rápida"**,
  rode Primeiros Socorros no Utilitário de Disco (Mac) ou Propriedades >
  Ferramentas > Verificar (Windows) e depois coloque o cartão de volta.

O GabagoolOS é um projeto de fãs, não é feito nem tem suporte da HiBy. Instalar
firmware é por sua conta e risco; tenha sempre à mão o arquivo oficial da HiBy.
