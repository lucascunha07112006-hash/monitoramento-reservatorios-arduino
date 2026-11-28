# Monitoramento de três reservatórios de água — Arduino Mega 2560

Trabalho AP1 de Arquitetura de Computadores (IBMEC), professor Clayton J. A. Silva. Turma de quinta-feira (turma 5A), **grupo 6**.

Cópia para portfólio do trabalho em grupo entregue em 14/11/2026 no repositório da disciplina.

![Painel do grupo com as três fileiras cheias](midia/foto_3_tres_fileiras_cheias.jpg)

## Apresentação do projeto

### A ideia

Prédios, fábricas e estações de tratamento guardam água em reservatórios, e alguém precisa saber o tempo todo **quanto de água tem em cada um**. Na prática isso é feito com um **sensor de nível** em cada reservatório, que informa o quanto ele está cheio. Com essa medida, o sistema mostra o nível e decide o que fazer: ligar uma bomba para encher, desligar quando está cheio, avisar quando algo precisa de manutenção.

O nosso projeto é um **painel de monitoramento de três reservatórios** (que chamamos de **fileiras 1, 2 e 3**) que simula esse sistema numa caixa de acrílico, controlado por um Arduino Mega 2560.

### O que é simulado e como

| No sistema real | No nosso painel |
| --- | --- |
| Sensor de nível de cada reservatório | Um **potenciômetro** (botão de girar) por reservatório, na frente da caixa. Girar o botão é como a água subir ou descer. |
| Medida do sensor | O Arduino lê o potenciômetro como um número de 0 a 1023 e converte em **porcentagem de 0% a 100%**. |
| Visor de nível na sala de controle | Uma **tela LCD 16×2** com a porcentagem das três fileiras (`F1 F2 F3`). |
| Indicador de nível de cada reservatório | Uma **coluna de 6 LEDs** por fileira, que acende de baixo para cima: 2 verdes, 2 amarelos e 2 vermelhos. |
| Alarme de reservatório cheio | Um **LED de aviso vermelho** por fileira, que acende quando ela chega a 100%. |
| Sirene | Um **buzzer**: quando as três fileiras ficam cheias ao mesmo tempo, os três avisos piscam e o buzzer apita junto. |
| Bombas que enchem os reservatórios | LEDs (no modo CPU, explicado abaixo), ligados e desligados por um programa. |

Regra das colunas (cada LED vale 1/6 da fileira):

| Nível | 0–16% | 17–33% | 34–49% | 50–66% | 67–83% | 84–99% | 100% |
| --- | --- | --- | --- | --- | --- | --- | --- |
| LEDs acesos | nenhum | 1 verde | 2 verdes | + 1 amarelo | + 2 amarelos | + 1 vermelho | todos + aviso |

### O painel funcionando, passo a passo

| O que aparece | O que está acontecendo |
| --- | --- |
| A caixa de acrílico azul, os três botões na frente e as colunas numeradas 1, 2 e 3 | Cada botão é o "sensor" de um reservatório. Tudo está vazio. |
| LCD com `F1 0%  F2 0%  F3 0%` | Os três reservatórios estão vazios: nenhum LED aceso. |
| O botão 1 é girado; a coluna 1 acende de baixo para cima (verdes, amarelos, vermelhos) e a LCD mostra a porcentagem subindo (por exemplo `F1 58%`) | O reservatório 1 está "enchendo". O painel acompanha em tempo real. |
| LCD com `F1 100%`; o primeiro LED de aviso acende | O reservatório 1 está cheio. |
| O botão 2 é girado até `F2 100%`; a coluna 2 enche e o segundo aviso acende | O reservatório 2 enche também. |
| O botão 3 é girado até `F3 100%` | O terceiro reservatório enche. |
| LCD com `100%  100%  100%`, as três colunas cheias e os três avisos acesos | **Alarme geral:** os três reservatórios estão cheios ao mesmo tempo. Nessa situação os avisos ficam piscando e o buzzer apita junto, até algum nível baixar. |

| Painel e potenciômetros | Fileira 1 subindo | As três cheias |
| --- | --- | --- |
| ![Caixa com os três potenciômetros na frente](midia/foto_1_painel_e_potenciometros.jpg) | ![Fileira 1 em 58% na LCD](midia/foto_2_fileira_1_subindo.jpg) | ![LCD com 100% nas três fileiras](midia/foto_3_tres_fileiras_cheias.jpg) |

### Onde entra a Arquitetura de Computadores

O painel acima é o **modo normal**. O trabalho da disciplina pede mais: que o Arduino **simule um pequeno computador** que controla as bombas dos reservatórios por um programa. Por isso o mesmo painel tem mais dois modos, escolhidos pelo Monitor Serial do computador:

| Modo | Como entra | O que faz |
| --- | --- | --- |
| **Normal** (liga assim) | `NORMAL` ou `SAIR` | O painel das fotos, em **tempo real**: cada botão move a sua coluna, a LCD mostra as porcentagens e o Monitor Serial escreve as leituras. |
| **CPU** (o pedido do trabalho) | `LOAD`, `RUN`, `AUTO`, `MEM`, `STATUS`... | Um **computador simulado**. Você escreve um programa em assembly, por exemplo "leia o reservatório 1; se estiver abaixo de 30%, ligue a bomba 1". O Arduino faz o papel de **montador** (transforma cada linha numa palavra binária de 16 bits), de **memória** (guarda as palavras em 128 posições, de `0x00` a `0x7F`), de **unidade de controle** (busca a palavra, separa os campos com operações de bits e executa) e de **ULA** (faz a comparação do nível com o limite). Cada reservatório tem a sua coluna: verdes = bomba ligada, amarelos = manutenção preventiva, vermelhos + aviso = manutenção corretiva com buzzer. |
| **Manutenção** (extra do grupo) | `MANUTENCAO` | **Pausa o tempo real.** O painel congela e obedece ao que você digita: `SET 2, 50` põe a fileira 2 em 50%, `LED 1, 4` acende um LED só, `BEEP 5` dá um bipe, `ALARME` simula as três cheias. Serve para conferir a montagem e para mostrar qualquer situação sem girar os botões. |

O caminho que o trabalho pede para explicar, com um exemplo:

```text
você digita        montador              memória           unidade de controle            saída
"CMP 1, 30"   ->   1001 01 00 00011110 -> MEM_PROG[0x01] -> busca -> decodifica -> ULA  -> FLAG_L = 1 (abaixo de 30%)
                                                                                       -> JL desvia -> ON 1 -> bomba 1 liga
```

O programa do teste 4.9 faz o controle automático completo: liga cada bomba abaixo de 30%, desliga acima de 80% e mantém o estado entre esses valores, repetindo a leitura a cada meio segundo. As decisões ficam no programa em assembly, não no código do Arduino.

### Peças

Arduino Mega 2560 · 3 potenciômetros de 10 kΩ · 18 LEDs nas colunas (6 verdes, 6 amarelos, 6 vermelhos) + 3 LEDs vermelhos de aviso · 21 resistores de 1 kΩ · LCD 16×2 (1602A) com resistores de 1 kΩ (contraste) e 220 Ω (luz de fundo) · buzzer com resistor de 100 Ω · caixa de acrílico, protoboard e jumpers.

## Integrantes

Trabalho feito em grupo, com todos participando ativamente:

- Vitor Maia
- Lucas Dos Santos Cunha
- Bernardo Eliziario
- Pedro Albuquerque
- Pedro Henrique Santiago

## Esquema das ligações

![Esquema das ligações — nível das 3 fileiras, versão 2](esquema_das_ligacoes/esquema_das_ligacoes.jpg)

- [Esquema em PDF](esquema_das_ligacoes/esquema_das_ligacoes.pdf) (versão 2, revisada)
- Resumo das ligações: [documentacao/funcionamento_do_sistema.md](documentacao/funcionamento_do_sistema.md#2-ligações)

## Organização das pastas

```text
Quinta-feira_Grupo6/
├── README.md                              esta página
├── tres_bombas_grupo6/
│   └── tres_bombas_grupo6.ino             código do Arduino (os 3 modos), com os nomes do grupo
├── documentacao/
│   ├── tabela_de_instrucoes.md            ISA da CPU e ISA de manutenção: opcodes, campos e palavras binárias
│   ├── arquitetura_cpu_simulada.md        MEM_PROG, PC, IR, ACC, UC, ULA, ciclo de instrução e onde cada um está no código
│   ├── modo_manutencao.md                 guia do modo manutenção, com exemplos prontos
│   └── funcionamento_do_sistema.md        montagem, pinagem, modos, comandos e como executar
├── esquema_das_ligacoes/
│   ├── esquema_das_ligacoes.jpg           imagem do esquema mostrada nesta página
│   └── esquema_das_ligacoes.pdf           o mesmo esquema em PDF
├── midia/
│   └── foto_1 a foto_3 (.jpg)             fotos do painel funcionando (modo normal)
└── testes/
    ├── roteiro_de_testes.md               itens 4.1 a 4.10 do enunciado + testes do modo manutenção
    └── saida_da_emulacao.txt              saída completa do sketch rodando cada teste em emulação
```

## Como usar

1. Abra `tres_bombas_grupo6/tres_bombas_grupo6.ino` na IDE do Arduino, escolha a placa **Arduino Mega or Mega 2560** e carregue.
2. Abra o monitor serial em **115200 baud** (antes era 9600), com final de linha **Nova linha**.
3. A placa faz um teste rápido (enche as colunas, acende os avisos, bip) e entra no **modo normal**.

### Modo manutenção em 30 segundos

```text
MANUTENCAO       ; para o tempo real: o painel congela como estava
SET 1, 100       ; coluna 1 cheia (6 LEDs + aviso)
SET 2, 100
SET 3, 100       ; as 3 cheias: avisos piscam e o buzzer apita
BUZOFF           ; silencia
CLRALL           ; apaga tudo
LED 2, 5         ; acende só o 5º LED (vermelho) da coluna 2
BEEP 3           ; bipe de 0,3 s
ESTADO           ; mostra o painel no serial
SAIR             ; volta ao tempo real
```

Cada linha mostra a palavra montada, por exemplo:

```text
> SET 2, 50
  MANUT | 0001100000110010   [OP=0001 C=10 R=00 VALOR=00110010] SET 2, 50
  -> coluna 2 em 50%: 3 de 6 LEDs acesos
     PAINEL: C1=000000 C2=111000 C3=000000 | avisos=000 | buzzer=0 | alarme=0
```

Lista completa e explicação: [documentacao/modo_manutencao.md](documentacao/modo_manutencao.md).

### Modo CPU (programa do enunciado)

```text
LOAD
READ 1        ; 0x00 lê o reservatório 1
CMP 1, 30     ; 0x01 ACC = nível - 30
JL 0x04       ; 0x02 abaixo de 30%? vai para 0x04
HALT          ; 0x03
ON 1          ; 0x04 liga a bomba 1
HALT          ; 0x05
END
RUN
*
```

`LOAD` abre a carga, cada instrução é confirmada com o endereço e a palavra binária, `END` confere os desvios, `RUN` e `STEP` (ou `*`) executam passo a passo e `AUTO` executa direto. `MEM`, `STATUS` e `STOP` funcionam a qualquer momento. `NORMAL` volta ao painel (o programa continua na memória).

## Documentação

| Documento | Conteúdo |
| --- | --- |
| [Tabela de instruções](documentacao/tabela_de_instrucoes.md) | Palavra de 16 bits, campos, os 15 opcodes da CPU e os 15 da manutenção, com a palavra binária completa de cada exemplo. |
| [Arquitetura da CPU simulada](documentacao/arquitetura_cpu_simulada.md) | Memória, registradores, ciclo busca → decodificação → execução, ULA, ACC em complemento de 2, erros e o caminho assembly → palavra → memória → execução. |
| [Modo manutenção](documentacao/modo_manutencao.md) | Para que serve, como entra e sai, cada instrução, o que aparece no serial e na LCD, receitas prontas para a apresentação. |
| [Funcionamento do sistema](documentacao/funcionamento_do_sistema.md) | Componentes, ligações, onde cada saída da CPU acende, regra das colunas, os três modos e os comandos. |
| [Roteiro de testes](testes/roteiro_de_testes.md) | Itens 4.1 a 4.10 e M1 a M10, com entrada, resultado esperado e resultado obtido em emulação; coluna para o resultado na placa. |

## Entregáveis do enunciado

| Entregável | Onde está |
| --- | --- |
| 1. Sketch identificado | [`tres_bombas_grupo6/tres_bombas_grupo6.ino`](tres_bombas_grupo6/tres_bombas_grupo6.ino) (cabeçalho com os nomes do grupo) |
| 2. Tabela de codificação binária, assembly, descrição, largura da palavra e campos | [`documentacao/tabela_de_instrucoes.md`](documentacao/tabela_de_instrucoes.md) |
| 3. Esquema das ligações | [`esquema_das_ligacoes/esquema_das_ligacoes.pdf`](esquema_das_ligacoes/esquema_das_ligacoes.pdf) |
| 4. Protótipo funcional | Apresentado em aula (fotos no começo desta página) |
| 5. Testes e programas em assembly, com resultados esperados e obtidos | [`testes/roteiro_de_testes.md`](testes/roteiro_de_testes.md) e [`testes/saida_da_emulacao.txt`](testes/saida_da_emulacao.txt) |

## Pinos e relação com o enunciado

- **Os pinos são os da montagem original do painel**, que já funcionava: colunas em 22–27, 30–35 e 38–43, avisos em 46–48, buzzer em 49 e LCD em 12, 11, 5, 4, 3 e 2. O código foi acrescentado em cima dela, sem mudar nenhum fio.
- **No modo CPU cada bomba é uma coluna:** verdes = bomba ligada, amarelos = preventivo, vermelhos + aviso = corretivo (buzzer no 49). O dígito da faixa (`INFO`) aparece na LCD. Tabela completa em [funcionamento_do_sistema.md](documentacao/funcionamento_do_sistema.md#3-saídas-da-cpu-na-nossa-placa).
- **Diferença em relação à pinagem de referência do enunciado (seção 3.3):** o enunciado pede segmentos em 22–28, bombas em 30–32, preventivos em 33–35, buzzer em 45 e um display de 7 segmentos; a montagem do grupo usa os pinos acima e mostra o dígito na LCD.
- **Modo normal e modo manutenção são extras do grupo.** Eles só mostram níveis e testam o painel; não ligam nem desligam bombas. Todas as decisões de bomba do controle automático (teste 4.9) estão no programa assembly armazenado, com `CMP` e desvios, como pede a seção 5.3.
- **A ISA de manutenção é separada da ISA da CPU.** Ela não grava na `MEM_PROG` nem participa da carga (`LOAD` … `END`); durante a carga nenhuma instrução é executada.
