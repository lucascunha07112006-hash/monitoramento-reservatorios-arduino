# Modo manutenção

**Grupo 6 (quinta-feira)** · Código: seções 3b e 13 de [`tres_bombas_grupo6.ino`](../tres_bombas_grupo6/tres_bombas_grupo6.ino)

## Para que serve

No modo normal o painel segue os potenciômetros o tempo todo e o monitor serial recebe uma linha de leituras a cada 0,4 s. Para consertar, revisar ou demonstrar o painel isso atrapalha: não dá para deixar a coluna 2 em exatamente 50%, testar um LED sozinho ou fazer o buzzer apitar sem girar os três potenciômetros até o fim.

O modo manutenção **pausa o tempo real** e passa o controle para você:

- os potenciômetros deixam de mexer no painel;
- o serial para de escrever leituras e só responde ao que você digita;
- o painel **congela como estava** e depois obedece às instruções de manutenção.

## Entrar e sair

| Digite | Efeito |
| --- | --- |
| `MANUTENCAO` (ou `MANUT`, `CONSERTO`, `REVISAO`) | Entra no modo manutenção. Vindo do tempo real, o painel fica como estava; vindo do modo CPU, começa apagado. |
| `SAIR` ou `NORMAL` | Volta ao tempo real. |
| `LOAD`, `RUN`, `MEM`... | Sai da manutenção direto para o modo CPU. |
| `AJUDA` | Lista as instruções de manutenção. |
| `ESTADO` (ou `STATUS`) | Mostra o painel: LEDs de cada coluna, nível, avisos e buzzer. |

Digite sem acento (`MANUTENCAO`). Maiúsculas e minúsculas valem igual.

## As instruções

`c` = coluna 1 a 3 · `l` = LED 1 a 6, de baixo para cima (1–2 verdes, 3–4 amarelos, 5–6 vermelhos) · `n` = 0 a 100 · `t` = 1 a 255, em unidades de 100 ms. A vírgula é opcional (`SET 2, 50` = `SET 2 50`) e `;` começa um comentário.

| Instrução | O que faz |
| --- | --- |
| `SET c, n` | A coluna c mostra n%, com a mesma regra do tempo real. 100% acende o aviso. Se as três ficarem em 100%, liga o alarme (avisos piscam, buzzer apita), como no painel de verdade. |
| `LED c, l` | Acende só o LED l da coluna c. |
| `LEDOFF c, l` | Apaga só o LED l da coluna c. |
| `FILL c` | Acende a coluna c inteira. |
| `CLR c` | Apaga a coluna c e o aviso dela. |
| `AVISO c` / `AVISOFF c` | Acende / apaga o LED de aviso "cheia" da coluna c (pinos 46, 47, 48). |
| `BUZON` / `BUZOFF` | Buzzer ligado direto / silencia tudo (BUZON, BEEP e ALARME). |
| `BEEP t` | Bipe de t × 100 ms. O serial continua respondendo durante o bipe. |
| `ALARME` | Simula as 3 fileiras cheias: os 3 avisos piscam e o buzzer apita junto. |
| `READ c` | Lê o potenciômetro da coluna c uma vez e mostra no serial (bom para conferir um potenciômetro). O painel não muda. |
| `ALL` / `CLRALL` | Acende os 21 LEDs / apaga tudo e silencia. |
| `TESTE` | Repete o teste de montagem do início (sobe as colunas, acende os avisos, bip). |

A regra das colunas (a mesma do tempo real e do esquema):

| Nível | 0–16% | 17–33% | 34–49% | 50–66% | 67–83% | 84–99% | 100% |
| --- | --- | --- | --- | --- | --- | --- | --- |
| LEDs acesos | 0 | 1 | 2 | 3 | 4 | 5 | 6 + aviso |

## O que aparece

Cada instrução aceita mostra a palavra montada, os campos, o que foi feito e o painel inteiro:

```text
> LED 1, 4
  MANUT | 0010010000000100   [OP=0010 C=01 R=00 VALOR=00000100] LED 1, 4
  -> LED 4 da coluna 1 (pino 25, amarelo) aceso
     PAINEL: C1=000100 C2=000000 C3=000000 | avisos=000 | buzzer=0 | alarme=0
```

Nos campos `C1=000100`, o primeiro dígito é o LED 1 (verde de baixo) e o último é o LED 6 (vermelho de cima).

Uma instrução errada é recusada e nada muda no painel:

```text
> LED 2, 7
  ERRO (instrucao rejeitada, o painel nao mudou): valor invalido para LED: '7' (use 1 a 6).
```

A LCD mostra o modo na linha de cima e as colunas na de baixo (`MAN` = coluna montada à mão, sem porcentagem):

```text
+----------------+     +----------------+
|MODO MANUTENCAO |     |MANUTENCAO  ALRM|   <- alarme ligado
| 50%  MAN  100% |     |100%  100%  100%|
+----------------+     +----------------+
```

## Como funciona por dentro

O modo manutenção usa o **mesmo caminho da CPU**, só que imediato:

```text
texto "SET 2, 50"
  -> MONTAGEM  (montarEExecutarManutencao): valida e codifica   0001 10 00 00110010
  -> DECODIFICAÇÃO (executarManutencao): (palavra >> 12) & 0x0F, (palavra >> 10) & 0x03 ...
  -> EXECUÇÃO: muda o estado do painel (ledsManut, avisoManut, nivelManut, alarmeManut)
  -> SAÍDA (aplicarPainelManutencao): copia o estado para os pinos
```

- A palavra tem o mesmo formato da CPU (4 + 2 + 2 + 8 bits) e é codificada pela mesma função `codificar()`. Os opcodes estão em [tabela_de_instrucoes.md](tabela_de_instrucoes.md#3-isa-de-manutenção-modo-manutenção).
- Cada coluna é guardada como **6 bits** (`ledsManut[c]`): `LED 1, 4` faz `ledsManut[0] |= 1 << 3` e `LEDOFF` faz `&= ~(1 << 3)`. É o mesmo tipo de operação de bits da decodificação.
- O `SET` converte a porcentagem em máscara: `quantos = map(n, 0, 100, 0, 6)` e `máscara = (1 << quantos) − 1`. Ex.: 50% → 3 LEDs → `000111` (no serial aparece `111000`, LED 1 primeiro).
- Nada é gravado na `MEM_PROG`: dá para entrar na manutenção, mexer no painel e voltar ao modo CPU com o programa intacto.
- Sem `delay()`: o BEEP e o pisca do ALARME são controlados com `millis()`, então o serial continua respondendo. A única exceção é o `TESTE`, que dura uns 3 s de propósito.
- A LCD só é reescrita quando o painel muda (não pisca) e, como nos outros modos, é reiniciada a cada 10 s contra ruído.

## Receitas para a apresentação

**Mostrar a regra das colunas sem girar potenciômetro**

```text
MANUTENCAO
SET 1, 16     ; 0 LEDs
SET 1, 17     ; 1 LED
SET 1, 50     ; 3 LEDs
SET 1, 99     ; 5 LEDs, sem aviso
SET 1, 100    ; 6 LEDs + aviso
```

**Mostrar o alarme das 3 fileiras cheias**

```text
SET 1, 100
SET 2, 100
SET 3, 100    ; avisos piscam e o buzzer apita
BUZOFF        ; silencia; as colunas e os avisos ficam acesos
```

**Conferir a montagem LED por LED**

```text
CLRALL
LED 1, 1
LED 1, 2      ; ... até LED 3, 6
AVISO 1
AVISO 2
AVISO 3
BEEP 3
READ 1        ; mostra o valor do potenciômetro 1
CLRALL
SAIR
```
