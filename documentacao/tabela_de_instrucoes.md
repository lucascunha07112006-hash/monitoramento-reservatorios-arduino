# Tabela de instruções e codificação binária

**Projeto:** Sistema programável de três bombas no Arduino Mega 2560
**Grupo 6 (quinta-feira):** Vitor Maia; Lucas Dos Santos Cunha; Bernardo Eliziario; Pedro Albuquerque; Pedro Henrique Santiago

Todas as palavras desta página foram geradas pelo montador do próprio sketch (ver [`testes/saida_da_emulacao.txt`](../testes/saida_da_emulacao.txt)).

## 1. Palavra, campos e memória

Palavra fixa de **W = 16 bits**, com quatro campos:

```text
 15 14 13 12 | 11 10 |  9  8 | 7  6  5  4  3  2  1  0
[  OPCODE   ] [BOMBA] [ 0 0 ] [        VALOR         ]
    4 bits     2 bits  2 bits         8 bits
```

| Campo | Bits | Codificação | Por que esse tamanho |
| --- | --- | --- | --- |
| OPCODE | 15–12 | `0001` a `1111` | 15 instruções + o código `0000`, proibido de propósito = 16 = 2⁴. Com 3 bits só caberiam 8. |
| BOMBA (x) | 11–10 | `01` = 1, `10` = 2, `11` = 3 | 3 bombas precisam de 2 bits. `00` = instrução sem bomba. |
| Reservado | 9–8 | sempre `00` | Qualquer outro valor torna a palavra inválida. Deixa a palavra com 16 bits (2 bytes do AVR) e sobra para expansão. |
| VALOR | 7–0 | `00000000` a `11111111` | 8 bits guardam 0 a 255: cobre `n` (0–100), endereço `a` (0x00–0x7F) e `t` do WAIT (0–255). |

**Por que o opcode `0000` é proibido?** A memória começa zerada. Se `0000` fosse uma instrução, uma posição vazia seria executável. Assim, executar uma posição vazia (ou uma palavra corrompida para zeros) dá erro de execução.

**Campos não usados** ficam em zero, e a UC confere isso antes de executar (função `palavraValida`). Exemplo: `ON 2` com VALOR diferente de zero é palavra inválida.

**Endereçamento:** 128 posições, `0x00` a `0x7F`, uma palavra por posição. Endereços sempre com `0x` e dois dígitos hexadecimais. O VALOR tem 8 bits, mas só `0x00`–`0x7F` são aceitos (o montador e a UC recusam `0x80` em diante).

**Capacidade lógica:** `128 × 16 = 2.048 bits = 256 bytes`. No Mega o vetor `uint16_t MEM_PROG[128]` ocupa exatamente esses 256 bytes de SRAM (de 8 KB). A ocupação é guardada à parte em `ponteiroCarga` (quantas posições foram carregadas, sempre de 0x00 em diante), então posição vazia e palavra zerada não se confundem.

## 2. ISA da CPU (modo CPU, a do enunciado)

A coluna "Palavra binária" tem os **16 bits completos**, incluindo os operandos.

| Instrução | Opcode | Formato | Exemplo | Palavra binária (16 b) | Operação |
| --- | --- | --- | --- | --- | --- |
| `READ x` | `0001` | bomba | `READ 1` | `0001010000000000` | Lê A0/A1/A2, converte para %, grava em NIVEL[x] e ACC e marca o nível como válido. |
| `INFO x` | `0010` | bomba | `INFO 3` | `0010110000000000` | Leitura nova (como READ) + mostra o dígito da faixa na LCD e no serial. |
| `ON x` | `0011` | bomba | `ON 2` | `0011100000000000` | Liga a bomba x (os 2 LEDs verdes da coluna x). |
| `OFF x` | `0100` | bomba | `OFF 3` | `0100110000000000` | Desliga a bomba x. |
| `LED x` | `0101` | bomba | `LED 1` | `0101010000000000` | Acende o preventivo da bomba x (os 2 LEDs amarelos da coluna x). |
| `LEDOFF x` | `0110` | bomba | `LEDOFF 2` | `0110100000000000` | Apaga o LED preventivo da bomba x. |
| `ALARM x` | `0111` | bomba | `ALARM 1` | `0111010000000000` | Liga a corretiva de x (2 vermelhos + aviso da coluna x) e o buzzer; avisa a bomba no serial. |
| `SILENCE x` | `1000` | bomba | `SILENCE 1` | `1000010000000000` | Desliga a corretiva de x; o buzzer só para quando não sobra nenhuma. |
| `CMP x, n` | `1001` | comparação | `CMP 1, 30` | `1001010000011110` | ACC = NIVEL[x] − n (sem leitura nova); acende exatamente um de L, Z, G. |
| `JMP a` | `1010` | desvio | `JMP 0x0A` | `1010000000001010` | PC = a. |
| `JL a` | `1011` | desvio | `JL 0x07` | `1011000000000111` | Se L = 1, PC = a; senão segue. |
| `JE a` | `1100` | desvio | `JE 0x09` | `1100000000001001` | Se Z = 1, PC = a; senão segue. |
| `JG a` | `1101` | desvio | `JG 0x0B` | `1101000000001011` | Se G = 1, PC = a; senão segue. |
| `WAIT t` | `1110` | tempo | `WAIT 10` | `1110000000001010` | Espera t × 100 ms (até 25,5 s) sem travar o serial; STOP cancela. |
| `HALT` | `1111` | sem operando | `HALT` | `1111000000000000` | Encerra normalmente, mantendo as saídas. |
| — | `0000` | inválido | — | `0000000000000000` | Posição vazia / palavra inválida: erro de execução. |

### Formatos

| Formato | Instruções | Layout (OP \| X \| R \| VALOR) |
| --- | --- | --- |
| Bomba | READ, INFO, ON, OFF, LED, LEDOFF, ALARM, SILENCE | `op` \| `x` \| `00` \| `00000000` |
| Comparação | CMP x, n | `1001` \| `x` \| `00` \| `n` (0–100) |
| Desvio | JMP, JL, JE, JG | `op` \| `00` \| `00` \| `a` (0x00–0x7F) |
| Tempo | WAIT t | `1110` \| `00` \| `00` \| `t` (0–255) |
| Sem operando | HALT | `1111` \| `00` \| `00` \| `00000000` |

### Exemplo de leitura de uma palavra

`CMP 1, 30` → `1001 01 00 00011110`

- `1001` = CMP
- `01` = bomba 1
- `00` = reservado
- `00011110` = 30

No código a UC separa os campos só com operações de bits (seção 9 do sketch):

```cpp
uint8_t opcode    = (IR >> 12) & 0x0F;   // 1001
uint8_t bomba     = (IR >> 10) & 0x03;   // 01
uint8_t reservado = (IR >> 8)  & 0x03;   // 00
uint8_t valor     =  IR        & 0xFF;   // 00011110
```

## 3. ISA de manutenção (modo manutenção)

**Mesma palavra de 16 bits e mesmos campos**; o campo de 2 bits passa a ser a **COLUNA** do painel e há outra tabela de opcodes. A palavra é montada, mostrada em binário, decodificada com as mesmas operações de bits e executada na hora (modo imediato). Ela **não** é gravada na `MEM_PROG`, então o programa da CPU não é apagado.

```text
 15 14 13 12 | 11 10  |  9  8 | 7  6  5  4  3  2  1  0
[  OPCODE   ] [COLUNA] [ 0 0 ] [        VALOR         ]
```

- COLUNA: `01` = coluna 1 (A0), `10` = coluna 2 (A1), `11` = coluna 3 (A2), `00` = sem coluna.
- VALOR: `n` do SET (0–100), número do LED `l` (1–6, de baixo para cima) ou `t` do BEEP (1–255 × 100 ms).

| Instrução | Opcode | Exemplo | Palavra binária (16 b) | O que faz |
| --- | --- | --- | --- | --- |
| `SET c, n` | `0001` | `SET 2, 50` | `0001100000110010` | Coluna c mostra n% com a regra do tempo real; 100% acende o aviso; as 3 em 100% ligam o alarme. |
| `LED c, l` | `0010` | `LED 1, 4` | `0010010000000100` | Acende o LED l da coluna c. |
| `LEDOFF c, l` | `0011` | `LEDOFF 3, 6` | `0011110000000110` | Apaga o LED l da coluna c. |
| `FILL c` | `0100` | `FILL 2` | `0100100000000000` | Acende os 6 LEDs da coluna c. |
| `CLR c` | `0101` | `CLR 1` | `0101010000000000` | Apaga a coluna c e o aviso dela. |
| `AVISO c` | `0110` | `AVISO 3` | `0110110000000000` | Acende o LED de aviso "cheia" da coluna c (46/47/48). |
| `AVISOFF c` | `0111` | `AVISOFF 3` | `0111110000000000` | Apaga o aviso da coluna c. |
| `BUZON` | `1000` | `BUZON` | `1000000000000000` | Buzzer ligado direto (2000 Hz). |
| `BUZOFF` | `1001` | `BUZOFF` | `1001000000000000` | Silencia: desliga BUZON, BEEP e ALARME. |
| `BEEP t` | `1010` | `BEEP 5` | `1010000000000101` | Bipe de t × 100 ms, sem travar o serial. |
| `ALARME` | `1011` | `ALARME` | `1011000000000000` | Simula as 3 fileiras cheias: avisos piscam e buzzer apita. |
| `READ c` | `1100` | `READ 2` | `1100100000000000` | Lê o potenciômetro da coluna c uma vez e mostra no serial (o painel não muda). |
| `ALL` | `1101` | `ALL` | `1101000000000000` | Acende os 21 LEDs. |
| `CLRALL` | `1110` | `CLRALL` | `1110000000000000` | Apaga tudo e silencia. |
| `TESTE` | `1111` | `TESTE` | `1111000000000000` | Teste de montagem (enche as colunas, avisos, bip). |
| — | `0000` | — | `0000000000000000` | Inválido, como na CPU. |

### Formatos da manutenção

| Formato | Instruções | Regra de validade (`palavraManutValida`) |
| --- | --- | --- |
| Coluna + nível | SET | COLUNA ≠ 00, VALOR ≤ 100 |
| Coluna + LED | LED, LEDOFF | COLUNA ≠ 00, 1 ≤ VALOR ≤ 6 |
| Coluna | FILL, CLR, AVISO, AVISOFF, READ | COLUNA ≠ 00, VALOR = 0 |
| Tempo | BEEP | COLUNA = 00, VALOR ≥ 1 |
| Sem operando | BUZON, BUZOFF, ALARME, ALL, CLRALL, TESTE | COLUNA = 00, VALOR = 0 |

Em todos os formatos os bits 9–8 têm de ser `00`.
