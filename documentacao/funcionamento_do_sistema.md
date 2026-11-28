# Funcionamento do sistema

**Grupo 6 (quinta-feira)** · Esquema: [`esquema_das_ligacoes.pdf`](../esquema_das_ligacoes/esquema_das_ligacoes.pdf)

## 1. Componentes

| Qtd. | Componente | Uso |
| --- | --- | --- |
| 1 | Arduino Mega 2560 + cabo USB | Hospeda o sketch e o monitor serial |
| 3 | Potenciômetro linear 10 kΩ | Nível das fileiras / reservatórios 1, 2 e 3 |
| 6 | LED verde | 1º e 2º LED de cada coluna |
| 6 | LED amarelo | 3º e 4º LED de cada coluna |
| 6 + 3 | LED vermelho | 5º e 6º LED de cada coluna + 3 avisos "cheia" |
| 21 | Resistor 1 kΩ | Um em série com cada LED |
| 1 | LCD 16×2 (1602A), sem I2C | Porcentagens / estado da CPU / modo manutenção |
| 1 | Resistor 1 kΩ | Contraste da LCD (V0 ao GND) |
| 1 | Resistor 220 Ω | Luz de fundo da LCD (pino A ao 5V) |
| 1 | Buzzer | Alarme das 3 fileiras cheias / corretiva da CPU (pino 49) |
| 1 | Resistor 100 Ω | Em série com o buzzer, protege o pino |
| — | Protoboard e jumpers | — |

## 2. Ligações

GND comum a tudo. Cada LED: pino do Mega → resistor de 1 kΩ → perna comprida do LED (+); perna curta (−) → GND.

| Pinos do Mega | Ligação |
| --- | --- |
| 5V e GND | Trilhos da protoboard |
| A0, A1, A2 | Cursor (perna do meio) dos potenciômetros 1, 2 e 3; as outras pernas no 5V e no GND |
| 22, 23, 24, 25, 26, 27 | Coluna 1 (A0): verde, verde, amarelo, amarelo, vermelho, vermelho (de baixo para cima) |
| 30, 31, 32, 33, 34, 35 | Coluna 2 (A1), mesma ordem |
| 38, 39, 40, 41, 42, 43 | Coluna 3 (A2), mesma ordem |
| 46, 47, 48 | LEDs de aviso "cheia" das fileiras 1, 2 e 3 |
| 49 | Buzzer (+) por resistor de 100 Ω; (−) no GND |
| 12, 11 | LCD RS (pino 4) e E (pino 6) |
| 5, 4, 3, 2 | LCD D4, D5, D6, D7 (pinos 11 a 14) |
| — | LCD: VSS (1), RW (5) e K (16) no GND; VDD (2) no 5V; V0 (3) no GND por 1 kΩ; A (15) no 5V por 220 Ω; D0–D3 (7 a 10) sem ligação |
| 28/29, 36/37, 44/45 | Livres (linha pulada no conector do Mega, para separar as colunas) |

A LCD é reiniciada pelo sketch a cada 10 s (`lcd.begin`), para se recuperar sozinha se algum ruído embaralhar a tela.

## 3. Saídas da CPU na nossa placa

A CPU simulada não usa nenhum pino novo: **cada bomba usa a sua própria coluna de LEDs**.

| Bomba | Ligada (`ON x`) — 2 verdes | Preventivo (`LED x`) — 2 amarelos | Corretivo (`ALARM x`) — 2 vermelhos + aviso |
| --- | --- | --- | --- |
| 1 | 22, 23 | 24, 25 | 26, 27 + 46 |
| 2 | 30, 31 | 32, 33 | 34, 35 + 47 |
| 3 | 38, 39 | 40, 41 | 42, 43 + 48 |

- **Buzzer (pino 49):** toca enquanto houver algum alarme corretivo ativo.
- **Display da faixa (`INFO x`):** o dígito aparece na LCD, no canto direito da linha de baixo (`D5`). A montagem não tem display de 7 segmentos.
- Os pinos são os mesmos da montagem original do painel, que já funcionava. A tabela de pinos de referência do enunciado (seção 3.3: segmentos em 22–28, bombas em 30–32, preventivos em 33–35, buzzer em 45) **não** foi seguida.

## 4. Regra das colunas (modo normal e `SET` da manutenção)

`LEDs acesos = map(porcentagem, 0, 100, 0, 6)` (divisão inteira):

| Nível | 0–16% | 17–33% | 34–49% | 50–66% | 67–83% | 84–99% | 100% |
| --- | --- | --- | --- | --- | --- | --- | --- |
| LEDs | 0 | 1 (verde) | 2 (verdes) | 3 (+amarelo) | 4 (+amarelo) | 5 (+vermelho) | 6 + aviso |

Quando as três fileiras estão em 100%, as colunas ficam cheias e os 3 avisos piscam junto com o buzzer (2000 Hz), em ciclos de 200 ms.

No tempo real cada leitura passa por uma **zona morta** de 6 unidades (de 0 a 1023): o tremor normal do potenciômetro não faz LED piscar, mas girar de verdade passa. As pontas (vazio e cheio) são sempre aceitas.

## 5. Os três modos

```text
              MANUTENCAO                       LOAD, RUN, MEM...
   NORMAL  ---------------->  MANUTENÇÃO  ------------------------>  CPU
(tempo real) <----------------             <------------------------
              SAIR / NORMAL                  MANUTENCAO
      ^                                                                |
      +----------------------------- NORMAL --------------------------+
```

| Modo | Lê potenciômetros? | Serial em tempo real? | Quem controla os LEDs e o buzzer |
| --- | --- | --- | --- |
| Normal | Sim, a cada 200 ms | Sim, uma linha a cada 200 ms | A regra das colunas |
| Manutenção | Só com `READ c` | Não | As instruções de manutenção digitadas |
| CPU | Só com `READ x` / `INFO x` | Não (só o rastro de cada instrução) | O programa em assembly da `MEM_PROG` |

Ao trocar de modo, o modo anterior apaga o que acendeu, então um nunca deixa LED aceso "por engano" no outro. Se a CPU estava executando, ela para (como `STOP`), mas o programa continua na memória.

## 6. Como executar

1. IDE do Arduino → placa **Arduino Mega or Mega 2560** → carregar `tres_bombas_grupo6.ino`. A biblioteca `LiquidCrystal` já vem com a IDE.
2. Monitor serial em **115200 baud**, final de linha **Nova linha** (ou Ambos NL e CR).
3. Ao ligar: teste de montagem (colunas sobem, avisos acendem, bip) e modo normal.

## 7. Comandos

| Comando | Modo | Função |
| --- | --- | --- |
| `NORMAL` / `SAIR` | todos | Volta ao tempo real |
| `MANUTENCAO` (`MANUT`, `CONSERTO`, `REVISAO`) | todos | Pausa o tempo real e controla o painel por instruções ([guia](modo_manutencao.md)) |
| `AJUDA` | todos | Lista os comandos (dentro da manutenção, lista as instruções de manutenção) |
| `LOAD` | → CPU | Zera a memória e abre a carga em `0x00` |
| `END` | CPU | Fecha a carga e confere os desvios |
| `RUN` / `STEP` ou `*` | CPU | Passo a passo a partir de `0x00` / executa uma instrução |
| `AUTO` | CPU | Execução contínua a partir de `0x00` |
| `STOP` | CPU | Cancela a execução (ou o WAIT) e desliga as saídas |
| `MEM` / `MEM 0x00 0x0F` | CPU | Tabela END \| PALAVRA BINÁRIA (toda ou intervalo) |
| `STATUS` | CPU | Modo, PC, IR, ACC, flags, níveis e saídas (na manutenção mostra o painel) |
| `FORCAR x n` / `FORCAR x OFF` | CPU (teste) | Fixa o nível lido da bomba x em n% / volta ao potenciômetro |
| `GRAVAR 0xNN <16 bits>` | CPU (teste) | Troca a palavra de uma posição carregada (palavra corrompida) |
