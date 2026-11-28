# Arquitetura da CPU simulada

**Grupo 6 (quinta-feira)** · Sketch: [`tres_bombas_grupo6.ino`](../tres_bombas_grupo6/tres_bombas_grupo6.ino)

## 1. Arquitetura simulada × arquitetura física

O ATmega2560 do Arduino Mega é um processador AVR de 8 bits, com seus próprios registradores (r0 a r31), 256 KB de flash e 8 KB de SRAM. Ele **não** é a CPU do trabalho: ele apenas roda o sketch que **simula** uma CPU inventada pelo grupo. Os registradores e a memória da CPU simulada são variáveis guardadas na SRAM do ATmega2560.

## 2. Onde está cada elemento no sketch

| Elemento | No código | Seção |
| --- | --- | --- |
| Memória de programa | `uint16_t MEM_PROG[128]` | 4 |
| PC (contador de programa) | `uint8_t PC` | 4 |
| IR (registrador de instrução) | `uint16_t IR` | 4 |
| ACC (acumulador) | `int8_t ACC` — 8 bits com sinal, complemento de 2 | 4 |
| Níveis das bombas | `uint8_t NIVEL[3]` + `bool nivelValido[3]` | 4 |
| Flags de comparação | `FLAG_L`, `FLAG_Z`, `FLAG_G` + `comparacaoValida` | 4 |
| Estado de controle | `ponteiroCarga`, `programaPronto`, `modo`, `motivoParada`, `esperando` | 4 |
| Saídas | `bombaLigada[3]`, `preventivoAtivo[3]`, `corretivoAtivo[3]`, `digitoDisplay` | 4 |
| Montador | `montarInstrucao()`, `codificar()`, `lerOperando...()` | 7 |
| Memória (gravar e consultar) | `gravarNaMemoria()`, `consultarMemoria()` | 8 |
| UC: busca, decodificação, execução e PC | `executarUmaInstrucao()`, `palavraValida()` | 9 |
| ULA | `ula_comparar()` | 9 |
| Aquisição analógica | `lerNivelPercentual()`, `lerPotenciometroMedia()`, `calcularPorcentagem()` | 10 |
| Saídas (LEDs das bombas, alarmes, buzzer) | `atualizarSaidas()`, `digitoDaFaixa()`, `atualizarLcd()` | 11 |
| Interface serial | `atenderSerial()`, `tratarLinha()` e os comandos `cmd...()` | 5 e 6 |

## 3. Caminho de uma instrução

```text
"CMP 1, 30"  --montador-->  1001010000011110  --gravarNaMemoria-->  MEM_PROG[0x01]
                                                                        |
            busca: IR = MEM_PROG[PC]  <---------------------------------+
            decodificação: (IR >> 12) & 0x0F = 1001 (CMP), (IR >> 10) & 0x03 = 01 ...
            execução: ula_comparar(NIVEL[0], 30) -> ACC, FLAG_L/Z/G
            atualização do PC: PC = PC + 1 (ou o endereço do desvio)
```

Depois de montada, a instrução só existe como palavra binária. A execução nunca olha o texto digitado, e o `MEM` mostra os bits guardados na memória, não o texto.

## 4. Ciclo de instrução (`executarUmaInstrucao`)

1. **Busca:** confere se `PC` aponta para posição carregada; `IR = MEM_PROG[PC]`.
2. **Decodificação:** separa OPCODE, BOMBA, reservado e VALOR com `>>` e `&`; `palavraValida()` confere se os campos combinam com o formato do opcode.
3. **Execução:** `switch (opcode)`.
4. **PC:** `PC = PC + 1`, ou o endereço do desvio, ou fica no HALT.
5. **Rastro:** `mostrarRastro()` escreve o endereço executado, o IR em binário, a instrução decodificada, o ACC, as flags, os níveis, as saídas e o próximo PC (ou "parado").

No modo `AUTO` o `loop()` executa **uma** instrução por volta. Entre uma e outra o serial é atendido, por isso `STOP`, `MEM` e `STATUS` funcionam durante a execução. O `WAIT` não usa `delay()`: guarda o instante em que começou e o `loop()` confere o relógio (`millis()`) a cada volta.

## 5. ULA e ACC

`CMP x, n` calcula `ACC = NIVEL[x] − n`, que vai de −100 a +100 e cabe em 8 bits com sinal (−128 a +127). Exatamente uma flag acende:

| Resultado | FLAG_L | FLAG_Z | FLAG_G |
| --- | --- | --- | --- |
| ACC < 0 | 1 | 0 | 0 |
| ACC = 0 | 0 | 1 | 0 |
| ACC > 0 | 0 | 0 | 1 |

**Exemplo negativo (teste 4.4):** nível 20%, `CMP 1, 30` → 20 − 30 = −10.
Em complemento de 2: +10 = `00001010`; inverte os bits → `11110101`; soma 1 → `11110110`. O serial mostra `ACC=-10 (11110110)`.

Só o `CMP` mexe nas flags. `READ` e `INFO` colocam o nível no ACC, mas não alteram as flags.

## 6. Conversão do nível e display

`porcentagem = map(leitura, 10, 1013, 0, 100)`, limitada a 0–100 com `constrain()`. A divisão inteira **corta** a parte decimal (512 → 50,05 → 50%). A folga de 10 nas pontas existe porque nem todo potenciômetro chega exatamente em 0 ou 1023. Cada leitura é a média de 8 conversões (a primeira é descartada).

| Faixa | 0–10 | 11–20 | 21–30 | 31–40 | 41–50 | 51–60 | 61–70 | 71–90 | 91–100 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Dígito | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |

O dígito aparece na LCD, no canto direito da linha de baixo (`D5`); a montagem do grupo não tem display de 7 segmentos. Ele fica até o próximo `INFO` ou até um `LOAD`/`RUN`/`AUTO`.

## 7. Modos e estados

| Estado (`modo`) | Entra com | Sai com |
| --- | --- | --- |
| SEM PROGRAMA | início | LOAD |
| CARGA | LOAD | END (sem pendências) |
| PRONTO | END | RUN / AUTO |
| PASSO A PASSO | RUN | HALT, STOP, erro |
| AUTOMÁTICO | AUTO | HALT, STOP, erro |
| PARADO | HALT, STOP, erro | RUN / AUTO / LOAD |

`LOAD` para tudo, desliga as saídas, apaga o display, zera a memória e os registradores. `RUN` e `AUTO` recomeçam do `0x00` com registradores, flags e saídas zerados, mantendo o programa. `HALT` mantém as saídas; `STOP` e erros de execução desligam bombas e alarmes.

Acima desses estados existem os três **modos do painel** (normal, manutenção e CPU, ver [funcionamento_do_sistema.md](funcionamento_do_sistema.md)). Sair do modo CPU não apaga a `MEM_PROG`.

## 8. Erros

| Tipo | Quando | O que acontece |
| --- | --- | --- |
| De montagem | mnemônico desconhecido, bomba inexistente, endereço sem `0x` ou fora de `0x00`–`0x7F`, `n` fora de 0–100, `t` acima de 255, operandos a mais ou a menos, memória cheia, END com desvio pendente | A linha é rejeitada, a memória não muda, a mensagem diz o motivo. |
| De execução | CMP sem leitura válida, desvio condicional sem CMP, palavra inválida (ex.: `0000...`), PC em posição não carregada, desvio para posição não carregada | A execução para, as saídas são desligadas e a mensagem diz o endereço. |

## 9. Versão de teste

Com `VERSAO_DE_TESTE = true` existem dois comandos que **não** são instruções da ISA:

- `FORCAR x n` fixa as leituras da bomba x em n% (teste das bordas de faixa, 4.6); `FORCAR x OFF` volta ao potenciômetro.
- `GRAVAR 0xNN <16 bits>` troca a palavra de uma posição já carregada (teste de palavra corrompida, 4.8).

O modo manutenção também não é instrução da CPU: é uma ISA separada, explicada em [modo_manutencao.md](modo_manutencao.md).
