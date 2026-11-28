# Roteiro de testes e programas em assembly

**Grupo 6 (quinta-feira)** · Trabalho AP1 · Sistema programável de três bombas · Arduino Mega 2560

## Como usar este arquivo

- Final de linha **Nova linha** no monitor serial.
- Todos os endereços de instrução estão em hexadecimal (`0x00` a `0x7F`).
- Cada teste traz a entrada, o resultado **esperado** e o resultado **obtido em emulação**: o sketch foi compilado com g++ junto de um Arduino simulado (serial, pinos, LCD e potenciômetros simulados) e cada roteiro foi digitado nele. A saída completa, linha por linha, está em [`saida_da_emulacao.txt`](saida_da_emulacao.txt).
- A coluna **Na placa** fica para o grupo marcar quando repetir o teste no protótipo (✔, foto ou trecho do serial).
- Os comandos `FORCAR` e `GRAVAR` são da versão de teste (`VERSAO_DE_TESTE = true`) e não são instruções da ISA. Ver [arquitetura_cpu_simulada.md](../documentacao/arquitetura_cpu_simulada.md#9-versão-de-teste).
- Na nossa placa cada bomba é uma coluna: verdes = bomba ligada, amarelos = preventivo, vermelhos + aviso = corretivo, buzzer no pino 49, dígito da faixa na LCD. Ver [funcionamento_do_sistema.md](../documentacao/funcionamento_do_sistema.md#3-saídas-da-cpu-na-nossa-placa).
- Monitor serial em **115200 baud**.

## 4.1 Armazenamento do programa

```text
LOAD
READ 1        ; 0x00
ON 1          ; 0x01
OFF 1         ; 0x02
HALT          ; 0x03
END
MEM 0x00 0x05
```

| End. | Assembly | Palavra esperada | OP | X | R | VALOR |
| --- | --- | --- | --- | --- | --- | --- |
| `0x00` | `READ 1` | `0001010000000000` | `0001` READ | `01` bomba 1 | `00` | `00000000` (não usado) |
| `0x01` | `ON 1` | `0011010000000000` | `0011` ON | `01` | `00` | `00000000` |
| `0x02` | `OFF 1` | `0100010000000000` | `0100` OFF | `01` | `00` | `00000000` |
| `0x03` | `HALT` | `1111000000000000` | `1111` HALT | `00` | `00` | `00000000` |

Depois, o mesmo programa com comentários, linha em branco e linha só de comentário:

```text
LOAD
; programa do teste 4.1 com comentarios

READ 1      ; le o reservatorio 1
   ; linha so de comentario
ON 1        ; liga a bomba 1
OFF 1       ; desliga a bomba 1
HALT
END
MEM 0x00 0x05
```

| # | Verificação | Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- | --- | --- |
| 1 | Carga não aciona saídas | Nenhum LED acende durante a carga; cada linha mostra endereço e palavra | ✔ só as mensagens `0x00 \| 0001010000000000 ... gravada` | |
| 2 | Endereços | `0x00` a `0x03` | ✔ `END: carga finalizada com 4 instrucao(oes), de 0x00 a 0x03` | |
| 3 | MEM | 4 palavras acima; `0x04` e `0x05` com 16 zeros; ocupação fora da tabela | ✔ `Ocupacao: 4 de 128 posicoes (64 de 2048 bits). Carregado: 0x00 a 0x03` | |
| 4 | Comentários | Linhas vazias e de comentário não ocupam posição; palavras e endereços iguais aos da versão sem comentários | ✔ `(linha vazia ou so comentario: ignorada, nenhuma posicao ocupada)`; MEM idêntico | |

## 4.2 Ciclo de instrução

Mesmo programa do 4.1, potenciômetro 1 em 50%:

```text
RUN
STEP
*
*
*
*            ; depois do HALT
```

| Passo | Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- | --- |
| STEP | `[0x00] IR=0001010000000000 READ 1`, ACC=+50, NIVEL B1=50%, `PROXIMO PC=0x01` | ✔ igual | |
| `*` | `[0x01] ... ON 1`, `bombas=100` (verdes da coluna 1, pinos 22 e 23), `PROXIMO PC=0x02` | ✔ igual | |
| `*` | `[0x02] ... OFF 1`, `bombas=000`, `PROXIMO PC=0x03` | ✔ igual | |
| `*` | `[0x03] IR=1111000000000000 HALT`, `PROXIMO: parado (HALT)` | ✔ igual | |
| `*` | Rejeitado: programa parado | ✔ `STEP ignorado: o programa esta parado (HALT, STOP ou erro)` | |

**No código:** busca = `IR = MEM_PROG[PC];` e decodificação = `(IR >> 12) & 0x0F`, `(IR >> 10) & 0x03`, `(IR >> 8) & 0x03`, `IR & 0xFF`, em `executarUmaInstrucao()` (seção 9).

## 4.3 Leitura independente das três bombas

Potenciômetros: 1 no mínimo, 2 no meio, 3 no máximo.

```text
LOAD
READ 1        ; 0x00
READ 2        ; 0x01
READ 3        ; 0x02
HALT          ; 0x03
END
AUTO
STATUS
```

| Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- |
| `NIVEL: B1=0% B2=50% B3=100%`; ACC = último lido = +100 (`01100100`); flags sem comparação | ✔ `NIVEL: B1=0% B2=50% B3=100%`, `ACC=+100 (01100100)`, `FLAGS: sem comparacao valida` | |

## 4.4 Comparação e desvios

```text
LOAD
READ 1        ; 0x00
CMP 1, 30     ; 0x01
JL 0x06       ; 0x02  abaixo de 30 -> LED 1
JE 0x08       ; 0x03  igual a 30   -> LED 2
JG 0x0A       ; 0x04  acima de 30  -> LED 3
HALT          ; 0x05  (nunca chega aqui)
LED 1         ; 0x06
HALT          ; 0x07
LED 2         ; 0x08
HALT          ; 0x09
LED 3         ; 0x0A
HALT          ; 0x0B
END
FORCAR 1 20
AUTO
FORCAR 1 30
AUTO
FORCAR 1 40
AUTO
```

| Nível | Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- | --- |
| 20% | `ACC=-10 (11110110)`, `L=1 Z=0 G=0`, JL desvia para `0x06`, preventivo 1 aceso, HALT em `0x07` | ✔ `preventivo=100`, `[0x07] ... HALT` | |
| 30% | `ACC=+0`, `L=0 Z=1 G=0`, JL não desvia, JE desvia para `0x08`, preventivo 2 | ✔ `preventivo=010`, `[0x09] ... HALT` | |
| 40% | `ACC=+10 (00001010)`, `L=0 Z=0 G=1`, JG desvia para `0x0A`, preventivo 3 | ✔ `preventivo=001`, `[0x0B] ... HALT` | |

**Resultado negativo em complemento de 2:** 20 − 30 = −10. +10 = `00001010` → inverte = `11110101` → +1 = `11110110`.

## 4.5 Bombas e alarmes

```text
LOAD
ON 1          ; 0x00
ON 2          ; 0x01
ON 3          ; 0x02
LED 1         ; 0x03
LED 2         ; 0x04
LED 3         ; 0x05
OFF 1         ; 0x06
OFF 2         ; 0x07
OFF 3         ; 0x08
LEDOFF 1      ; 0x09
LEDOFF 2      ; 0x0A
LEDOFF 3      ; 0x0B
ALARM 1       ; 0x0C
ALARM 2       ; 0x0D
SILENCE 1     ; 0x0E
SILENCE 2     ; 0x0F
HALT          ; 0x10
END
RUN           ; e * em cada passo (ou AUTO)
```

| Passo | Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- | --- |
| `0x00`–`0x02` | `bombas=100`, `110`, `111` (verdes das colunas 1, 2, 3) | ✔ | |
| `0x03`–`0x05` | `preventivo=100`, `110`, `111` (amarelos das colunas 1, 2, 3); bombas continuam ligadas | ✔ | |
| `0x06`–`0x0B` | Bombas e preventivos apagam um a um | ✔ | |
| `0x0C` ALARM 1 | `corretivo=100 buzzer=1` + `ALARME CORRETIVO: bomba 1`; vermelhos da coluna 1 + aviso 46 | ✔ | |
| `0x0D` ALARM 2 | `corretivo=110 buzzer=1` | ✔ | |
| `0x0E` SILENCE 1 | `corretivo=010 buzzer=1` — o buzzer **continua** | ✔ `buzzer continua ligado (ainda ha corretiva ativa)` | |
| `0x0F` SILENCE 2 | `corretivo=000 buzzer=0` | ✔ `buzzer desligado` | |
| Pinos | `ON 1`, `LED 2`, `ALARM 3`, `ALARM 1`, `SILENCE 3`: cada saída na coluna da sua bomba | ✔ `C1=110000` → `C2=001100` → `C3=000011 avisos=001 buzzer(pino 49)=SOM` → `C1=110011 avisos=101` → `C3=000000 avisos=100`, buzzer continua (bloco "TESTE 4.5 (continuacao)") | |

## 4.6 Display

Parte 1 — potenciômetros reais (1 no meio, 2 no máximo, 3 no mínimo):

```text
LOAD
INFO 1        ; 0x00
INFO 2        ; 0x01
INFO 3        ; 0x02
HALT          ; 0x03
END
AUTO
```

Parte 2 — bordas das faixas com dados controlados:

```text
LOAD
INFO 1        ; 0x00
HALT          ; 0x01
END
FORCAR 1 10
AUTO          ; repetir com 11, 70, 71, 90 e 91
FORCAR 1 OFF
```

| Nível | Dígito esperado | Obtido (emulação) | Na placa (LCD `D_`) |
| --- | --- | --- | --- |
| 50% (pot. 1) | 5 | ✔ `INFO: bomba 1 = 50% -> digito 5` | |
| 100% (pot. 2) | 9 | ✔ `bomba 2 = 100% -> digito 9` | |
| 0% (pot. 3) | 1 | ✔ `bomba 3 = 0% -> digito 1` | |
| 10% / 11% | 1 / 2 | ✔ 1 / 2 | |
| 70% / 71% | 7 / 8 | ✔ 7 / 8 | |
| 90% / 91% | 8 / 9 | ✔ 8 / 9 | |

## 4.7 Memória

| # | Entrada | Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- | --- | --- |
| 1 | `MEM` e `MEM 0x00 0x0F` | Tabela END \| PALAVRA BINÁRIA com 128 ou 16 linhas | ✔ | |
| 2 | `LOAD`, 127 × `OFF 1`, `HALT` | Ocupa `0x00` a `0x7F` (HALT em `0x7F`) | ✔ `0x7F \| 1111000000000000 ... HALT gravada` | |
| 3 | mais um `OFF 1` | Rejeitado | ✔ `memoria cheia: as 128 posicoes (0x00 a 0x7F) ja estao ocupadas` | |
| 4 | `END`, `MEM 0x7C 0x7F`, `STATUS` | `128 de 128 posicoes (2048 de 2048 bits)`; MEM não muda PC, memória nem saídas | ✔ | |

## 4.8 Tratamento de erros

| # | Entrada | Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- | --- | --- |
| 1 | `PULA 1` (na carga) | Instrução desconhecida, linha rejeitada | ✔ `mnemonico desconhecido: 'PULA'` | |
| 2 | `READ 4` | Bomba inválida | ✔ `bomba inexistente: 4` | |
| 3 | `JMP 5` | Endereço decimal recusado | ✔ `endereco sem 0x: '5'` | |
| 4 | `JMP 0x80` | Fora da faixa | ✔ `endereco fora da faixa: 0x80` | |
| 5 | `CMP 1, 101` / `WAIT 300` | Fora da faixa | ✔ `operando fora da faixa: 101` / `300` | |
| 6 | `HALT 1` | Operando a mais | ✔ `excesso de operandos` | |
| 7 | `CMP 1, 30` como 1ª instrução, `RUN`, `*` | Erro de execução, saídas desligadas | ✔ `ERRO DE EXECUCAO em 0x00 ...: CMP sem leitura valida da bomba 1` | |
| 8 | `JL 0x01` como 1ª instrução | Desvio sem comparação | ✔ `ERRO DE EXECUCAO em 0x00 ...: desvio condicional sem comparacao valida` | |
| 9 | `READ 1`, `HALT`, `END`, `GRAVAR 0x01 0000000000000000`, `RUN`, `*`, `*` | Palavra inválida detectada pela UC | ✔ `ERRO DE EXECUCAO em 0x01 ...: palavra invalida 0000000000000000 (opcode 0000 nao existe)` | |
| 10 | `READ 1`, `JMP 0x05`, `END` | END recusado (destino não carregado) | ✔ `PENDENCIA: em 0x01 (JMP 0x05) o destino nao esta carregado` | |
| 11 | `READ 1`, `END` (sem HALT), `RUN`, `*`, `*` | Execução em posição não carregada | ✔ `ERRO DE EXECUCAO em 0x01 ...: PC=0x01 aponta para posicao nao carregada` | |

## 4.9 Controle automático

Liga cada bomba abaixo de 30%, desliga acima de 80% e mantém o estado entre 30% e 80% (inclusive). As decisões estão no programa em assembly (CMP + desvios), não no sketch.

```text
LOAD
READ 1        ; 0x00 bomba 1
CMP 1, 30     ; 0x01
JL 0x06       ; 0x02 abaixo de 30% -> liga
CMP 1, 80     ; 0x03
JG 0x08       ; 0x04 acima de 80% -> desliga
JMP 0x09      ; 0x05 entre 30 e 80: mantem
ON 1          ; 0x06
JMP 0x09      ; 0x07
OFF 1         ; 0x08
READ 2        ; 0x09 bomba 2
CMP 2, 30     ; 0x0A
JL 0x0F       ; 0x0B
CMP 2, 80     ; 0x0C
JG 0x11       ; 0x0D
JMP 0x12      ; 0x0E
ON 2          ; 0x0F
JMP 0x12      ; 0x10
OFF 2         ; 0x11
READ 3        ; 0x12 bomba 3
CMP 3, 30     ; 0x13
JL 0x18       ; 0x14
CMP 3, 80     ; 0x15
JG 0x1A       ; 0x16
JMP 0x1B      ; 0x17
ON 3          ; 0x18
JMP 0x1B      ; 0x19
OFF 3         ; 0x1A
WAIT 5        ; 0x1B espera 0,5 s
JMP 0x00      ; 0x1C repete
END
AUTO
```

| # | Níveis (B1, B2, B3) | Esperado (bombas) | Obtido (emulação) | Na placa |
| --- | --- | --- | --- | --- |
| 1 | 19%, 50%, 100% | `100`: B1 liga (< 30), B2 mantém desligada, B3 desliga (> 80) | ✔ `bombas=100` | |
| 2 | 50%, 9%, 50% (B1 subiu, B2 desceu) | `110`: B1 **mantém** ligada, B2 liga, B3 mantém desligada | ✔ `bombas=110` | |
| 3 | 89%, 9%, 50% (B1 subiu acima de 80) | `010`: B1 desliga | ✔ `bombas=010` | |
| 4 | `STATUS` durante o loop | Mostra `WAIT em andamento, faltam ... ms`, sem parar o programa | ✔ | |
| 5 | `STOP` | Execução cancelada (mesmo no meio do WAIT), saídas desligadas, `Modo: PARADO (STOP)` | ✔ | |

## 4.10 HALT e conceitos

| # | Verificação | Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- | --- | --- |
| 1 | Programa finito (4.2 ou 4.4) | Termina em HALT, saídas mantidas, `STEP` ignorado até novo `RUN`/`AUTO` | ✔ ver 4.2 | |
| 2 | Cada integrante localiza no sketch: memória, PC, IR, ACC, UC, ULA e montador | Tabela da seção 2 de [arquitetura_cpu_simulada.md](../documentacao/arquitetura_cpu_simulada.md#2-onde-está-cada-elemento-no-sketch) | — | |
| 3 | Caminho assembly → palavra → memória → busca → decodificação → execução | Seção 3 do mesmo arquivo | — | |

## Testes do modo manutenção (M1 a M10)

Potenciômetros em 50%, 100% e 18% antes de entrar.

| # | Entrada | Esperado | Obtido (emulação) | Na placa |
| --- | --- | --- | --- | --- |
| M1 | `MANUTENCAO` | Para o tempo real; painel congelado: C1 = 3 LEDs, C2 = 6 + aviso, C3 = 1; LCD `MODO MANUTENCAO` | ✔ `C1=111000 C2=111111 C3=100000 avisos=010`; nenhuma linha `A0=...` até o `SAIR` | |
| M2 | girar o potenciômetro 1 até o mínimo | Nada muda | ✔ painel igual | |
| M3 | `SET 2, 50` | Palavra `0001100000110010`; coluna 2 com 3 LEDs, aviso 2 apaga | ✔ `C2=111000`, `avisos=000` | |
| M4 | `LED 1, 4` · `LEDOFF 1 1` · `FILL 3` · `CLR 3` · `AVISO 3` · `AVISOFF 3` | Cada um mexe só no que diz (vírgula opcional) | ✔ `C1=111100` → `011100`; C3 `111111` → `000000`; aviso 3 acende e apaga | |
| M5 | `BEEP 5` · `BUZON` · `BUZOFF` | Bipe de 0,5 s sem travar o serial; buzzer contínuo; silencia | ✔ som no pino 49 e mudo após 500 ms; BUZON/BUZOFF ok | |
| M6 | `SET 1, 100` · `SET 2, 100` · `SET 3, 100` · `BUZOFF` | Na 3ª, ALARME: avisos piscam e buzzer apita (200 ms); LCD `MANUTENCAO  ALRM`; BUZOFF para o pisca e deixa os avisos acesos | ✔ `alarme=1`, avisos `111`/`000` alternando; depois `avisos=111 buzzer mudo` | |
| M7 | `READ 1` · `ALL` · `CLRALL` · `ALARME` · `ESTADO` · `TESTE` | Lê A0 sem mudar o painel; acende/apaga tudo; alarme manual; estado completo; teste de montagem | ✔ | |
| M8 | Erros: `SET 4, 50`, `SET 1, 101`, `SET 1`, `LED 2, 7`, `LED 2, 0`, `FILL`, `BEEP 0`, `BEEP 256`, `BUZON 1`, `XYZ 1`, `SET 1, 50 9` | Todas recusadas, painel igual | ✔ `ERRO (instrucao rejeitada, o painel nao mudou): ...` com o motivo de cada uma | |
| M9 | `SAIR` | Volta ao tempo real: colunas seguem os potenciômetros | ✔ `C1=000000` (pot. 1 em 0%), LCD ` F1    F2    F3 ` | |
| M10 | `MANUTENCAO` no meio de um programa em `RUN`, depois `SET 2, 33`, `SAIR`, `AUTO` | A CPU para, a manutenção começa apagada, o programa continua na memória e roda de novo | ✔ bloco "TESTE M10" no fim de `saida_da_emulacao.txt` | |
