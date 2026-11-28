/*
  ==============================================================
   Nível das 3 fileiras: LCD 16x2 + colunas de LED + avisos
   + CPU simulada do trabalho (Três Bombas) + modo manutenção
   Arduino Mega 2560 — Quinta-feira, Grupo 6
  ==============================================================

  GRUPO — Turma 5A (quinta-feira)
    Vitor Maia, Lucas Dos Santos Cunha, Bernardo Eliziario,
    Pedro Albuquerque e Pedro Henrique Santiago

  O QUE ESTE CÓDIGO FAZ
    É o mesmo painel de antes (mesmos pinos, mesmas peças), com duas
    coisas acrescentadas: a CPU simulada que o trabalho pede e um modo
    de manutenção. Os três modos são trocados pelo Monitor Serial.

    MODO NORMAL (liga assim) — o painel de sempre, em TEMPO REAL
      Lê os 3 potenciômetros e mostra quanto cada fileira está cheia
      (0% = vazia, 100% = cheia):
        - na LCD, em números;
        - numa coluna de 6 LEDs para cada fileira, que acende de baixo
          para cima: 2 verdes, depois 2 amarelos, depois 2 vermelhos;
        - num LED de aviso por fileira, que acende quando ela fica 100% cheia.
      Quando as 3 fileiras ficam cheias ao mesmo tempo, os 3 LEDs de aviso
      piscam e o buzzer apita junto.

      Como a tela fica:     +----------------+
                            | F1    F2    F3 |  <- fixa (F = fileira)
                            |100%   50%    0%|  <- atualiza sozinha
                            +----------------+

      Quantos LEDs acendem em cada coluna (cada LED vale 1/6 da fileira):
          0% a 16%  -> nenhum
         17% a 33%  -> 1  (1 verde)
         34% a 49%  -> 2  (os 2 verdes)
         50% a 66%  -> 3  (+ 1 amarelo)
         67% a 83%  -> 4  (+ o outro amarelo)
         84% a 99%  -> 5  (+ 1 vermelho)
           100%     -> 6  (todos: fileira cheia, e o LED de aviso acende)

    MODO MANUTENÇÃO (digite MANUTENCAO) — painel PARADO, você manda
      Para de ler os potenciômetros e de escrever dados em tempo real.
      O painel congela como estava e passa a obedecer só às instruções
      que você digitar. Cada linha é MONTADA numa palavra de 16 bits
      (mostrada em binário), DECODIFICADA com operações de bits e
      EXECUTADA na hora. Exemplos:
        SET 2, 50    coluna 2 mostrando 50%     LED 1, 4   acende o 4º LED da coluna 1
        AVISO 3      acende o aviso "cheia" 3   BEEP 5     bipe de 0,5 s
        ALARME       simula as 3 fileiras cheias (avisos piscam + buzzer)
      AJUDA lista todas; ESTADO mostra o painel; SAIR volta ao tempo real.
      (Também aceita MANUT, CONSERTO ou REVISAO para entrar.)

    MODO CPU (digite LOAD, RUN, AUTO, STEP, *, STOP, MEM, STATUS...)
      A CPU simulada do trabalho. Você digita um programa em assembly
      (READ 1, CMP 1, 30, JL 0x05...) e este sketch faz o papel de:
        - MONTADOR: valida cada linha e transforma em uma palavra binária;
        - MEMÓRIA:  guarda as palavras em MEM_PROG (128 posições, 0x00 a 0x7F);
        - UC (unidade de controle): busca a palavra em MEM_PROG[PC], coloca
          no IR, separa os campos com operações de bits e executa;
        - ULA: faz a subtração e a comparação do CMP.
      O texto digitado NUNCA é usado para executar: depois de montado, só
      existe a palavra binária na memória. NORMAL volta ao painel.

    Por que separar em modos? Os três usam os mesmos LEDs e o mesmo
    buzzer. Se funcionassem ao mesmo tempo, um apagaria o que o outro acendeu.

  MODO CPU NA NOSSA PLACA (nenhum pino novo: cada bomba é uma coluna)
                     2 verdes      2 amarelos        2 vermelhos + aviso
                     (bomba ON)    (preventivo LED)  (corretivo ALARM)
      Bomba 1:       22, 23        24, 25            26, 27 + 46
      Bomba 2:       30, 31        32, 33            34, 35 + 47
      Bomba 3:       38, 39        40, 41            42, 43 + 48
      Buzzer (49): toca enquanto houver algum alarme corretivo.
      Display da faixa (INFO): aparece na LCD, no canto direito ("D5").

  ONDE ESTÁ CADA PEÇA DA ARQUITETURA (para a apresentação)
    MEM_PROG, PC, IR, ACC, NIVEL, FLAG_L/Z/G .... seção 4 (variáveis)
    Montador ..................................... seção 7 (montarInstrucao)
    Memória (gravar e consultar) ................. seção 8
    UC: busca, decodificação e execução .......... seção 9 (executarUmaInstrucao)
    ULA .......................................... seção 9 (ula_comparar)
    Leitura dos potenciômetros ................... seção 10
    Modo normal (painel em tempo real) ........... seção 10b
    Saídas da CPU (bombas, alarmes, buzzer) ...... seção 11
    Interface serial (comandos) .................. seções 5 e 6
    Modo manutenção (ISA de manutenção) .......... seções 3b e 13

  COMO USAR
    1) Carregue o sketch. Abra o Monitor Serial com velocidade 115200
       (canto de baixo) e "Nova linha" (ou "Ambos NL e CR").
    2) Modo CPU: LOAD, as instruções (uma por linha, Enter em cada) e END.
    3) RUN + STEP (ou *) executa passo a passo; AUTO executa direto.
       STOP cancela. MEM mostra a memória; STATUS, os registradores.
    Exemplo (CPU):              Exemplo (manutenção):
        LOAD                        MANUTENCAO
        READ 1    ; fileira 1       SET 1, 100
        INFO 1    ; faixa na LCD    SET 2, 100
        HALT                        SET 3, 100   ; as 3 cheias: pisca e apita
        END                         BUZOFF
        RUN                         CLRALL
        *                           SAIR

  LIGAÇÕES (as mesmas de antes — ver esquema_das_ligacoes)
    Potenciômetros (3 pernas cada):
      uma ponta   -> 5V
      o MEIO      -> A0 (fileira 1), A1 (fileira 2), A2 (fileira 3)
      outra ponta -> GND

    LEDs (as colunas e os de aviso são todos ligados do mesmo jeito):
      pino do Mega -> resistor de 1k -> perna COMPRIDA do LED (+)
      perna CURTA do LED (-) -> GND

                    verdes    amarelos   vermelhos   aviso "cheia"
      Coluna 1:     22, 23    24, 25     26, 27      46     (potenciômetro A0)
      Coluna 2:     30, 31    32, 33     34, 35      47     (potenciômetro A1)
      Coluna 3:     38, 39    40, 41     42, 43      48     (potenciômetro A2)

    Buzzer:
      pino 49 do Mega -> resistor de 100 ohms -> perna + do buzzer
      perna - do buzzer -> GND

    LCD 1602A ligada direto (16 pinos, sem plaquinha I2C atrás):
      pino 1  VSS -> GND
      pino 2  VDD -> 5V
      pino 3  V0  -> GND, passando por um resistor de 1k (contraste)
      pino 4  RS  -> pino 12 do Mega
      pino 5  RW  -> GND
      pino 6  E   -> pino 11 do Mega
      pinos 7 a 10 (D0 a D3) -> não ligar
      pino 11 D4  -> pino 5 do Mega
      pino 12 D5  -> pino 4 do Mega
      pino 13 D6  -> pino 3 do Mega
      pino 14 D7  -> pino 2 do Mega
      pino 15 A   -> 5V, passando por um resistor de 220 ohms (luz de fundo)
      pino 16 K   -> GND
    A LCD é reiniciada sozinha a cada 10 s: se um ruído embaralhar a tela,
    ela volta ao normal sem precisar resetar a placa.

  SE ALGO NÃO FUNCIONAR
    - Letras estranhas no Monitor Serial: a velocidade tem que ser 115200
      (antes era 9600; a CPU escreve bastante e precisa ser mais rápida).
    - Digitou e nada acontece: no canto de baixo do Monitor Serial,
      escolha "Nova linha".
    - Ao ligar, roda um teste de montagem: cada coluna "enche" uma vez,
      depois os 3 LEDs de aviso acendem um por um e o buzzer dá um bip.
      Um LED que não acende no teste está virado (inverta as pernas),
      sem resistor ou fio, ou no pino errado.
    - Buzzer mudo no teste: confira o lado + e o -, e o fio do pino 49.
    - LCD com letras fracas: troque o resistor do pino 3 por um menor
      (ou ligue o pino 3 direto no GND). Quadradinhos atrás das letras:
      use um resistor maior (2,2k).
    - Quadradinhos só na linha de cima: a LCD não está recebendo
      comandos. Confira os fios RS, E, D4, D5, D6 e D7.
    - Os avisos nunca acendem, mesmo girando tudo? A fileira precisa
      chegar a 100%. Veja no Monitor Serial se chega; se parar
      em 99%, diminua o LEITURA_CHEIO na seção 2.
*/


#include <LiquidCrystal.h>   // biblioteca da LCD (já vem na IDE do Arduino)
#include <ctype.h>     // toupper, isdigit, isxdigit
#include <string.h>    // strcmp, strlen
#include <stdlib.h>    // strtol


// =====================================================================
// 1. PINOS — os mesmos da montagem que já funcionava
// =====================================================================
// Por que dar nomes aos pinos? Se um fio mudar de lugar, você troca
// só aqui em cima, e não no meio do código.
const int POT_FILEIRA_1 = A0;
const int POT_FILEIRA_2 = A1;
const int POT_FILEIRA_3 = A2;
const int POTENCIOMETROS[3] = { POT_FILEIRA_1, POT_FILEIRA_2, POT_FILEIRA_3 };

// Pinos da LCD, nesta ordem: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// Pinos dos LEDs. Cada coluna é uma LISTA (em C++ se chama "array").
// A ordem da lista é a ordem em que os LEDs acendem: o primeiro acende
// com a fileira quase vazia, e o último só quando ela está cheia.
// A posição na lista começa no 0: LEDS_COLUNA_1[0] é o 22, [5] é o 27.
//                           verde verde amarelo amarelo vermelho vermelho
const int LEDS_COLUNA_1[] = { 22,   23,    24,     25,      26,      27 };  // A0
const int LEDS_COLUNA_2[] = { 30,   31,    32,     33,      34,      35 };  // A1
const int LEDS_COLUNA_3[] = { 38,   39,    40,     41,      42,      43 };  // A2
const int LEDS_POR_COLUNA = 6;
// As 3 colunas numa lista só, para acessar pelo número: COLUNAS[1] é a coluna 2.
const int* const COLUNAS[3] = { LEDS_COLUNA_1, LEDS_COLUNA_2, LEDS_COLUNA_3 };

// LEDs de aviso: cada um acende quando a sua fileira fica cheia
const int AVISO_CHEIA_1 = 46;
const int AVISO_CHEIA_2 = 47;
const int AVISO_CHEIA_3 = 48;
const int AVISOS[3] = { AVISO_CHEIA_1, AVISO_CHEIA_2, AVISO_CHEIA_3 };

const int BUZZER = 49;

// Modo CPU: cada bomba usa a SUA coluna (posições na lista da coluna).
//   bomba ligada (ON) ........ 2 verdes   -> posições 0 e 1
//   preventivo (LED) ......... 2 amarelos -> posições 2 e 3
//   corretivo (ALARM) ........ 2 vermelhos -> posições 4 e 5, + o LED de aviso
const int POS_BOMBA       = 0;
const int POS_PREVENTIVO  = 2;
const int POS_CORRETIVO   = 4;

const bool USAR_LCD = true;                       // false = não usa a LCD
const unsigned long ATUALIZAR_LCD_A_CADA = 200;   // ms (5 vezes por segundo)
const unsigned long REINICIAR_LCD_A_CADA = 10000; // ms: lcd.begin() de novo, contra ruído


// =====================================================================
// 2. AJUSTES
// =====================================================================
// O Arduino lê o potenciômetro como um número de 0 a 1023.
// Estes dois valores dizem qual leitura conta como 0% e qual conta
// como 100%. A folguinha nas pontas existe porque nem todo
// potenciômetro chega exatamente em 0 ou em 1023.
// Para calibrar: gire até o fim, veja a leitura no Monitor Serial
// e ajuste estes números.
const int LEITURA_VAZIO = 10;
const int LEITURA_CHEIO = 1013;

// Quantas leituras fazer para tirar a média (deixa o número estável)
const int QUANTAS_LEITURAS = 10;

// Som do buzzer, em hertz (vibrações por segundo).
// Número maior = som mais agudo. Teste entre 1000 e 4000.
const int SOM_DO_BUZZER = 2000;

// Versão de teste: liga os comandos FORCAR e GRAVAR, usados nos testes
// 4.6 (níveis controlados) e 4.8 (palavra corrompida). Ver seção 6.
const bool VERSAO_DE_TESTE = true;

// Modo normal: zona morta (quanto a leitura precisa mudar para valer),
// de quanto em quanto tempo o painel é atualizado e de quanto em quanto
// tempo as leituras são escritas no Monitor Serial.
const int ZONA_MORTA = 6;
const unsigned long ATUALIZAR_PAINEL_A_CADA = 200;   // ms (5 vezes por segundo, como antes)
const unsigned long MOSTRAR_SERIAL_A_CADA   = 200;   // ms

const long    VELOCIDADE_SERIAL   = 115200;  // antes era 9600: a CPU escreve bastante
const uint8_t TAMANHO_MAX_LINHA   = 60;      // caracteres por linha digitada


// =====================================================================
// 3. ISA — CONJUNTO DE INSTRUÇÕES DA CPU SIMULADA (detalhes em documentacao/tabela_de_instrucoes.md)
// =====================================================================
// Palavra de W = 16 bits:
//
//    bit: 15 14 13 12 | 11 10 |  9  8 | 7  6  5  4  3  2  1  0
//         [  OPCODE  ] [BOMBA] [ 0 0 ] [         VALOR        ]
//
//   OPCODE (4 bits): qual instrução. 15 instruções + o 0000 reservado = 16 = 2^4.
//   BOMBA  (2 bits): 01 = bomba 1, 10 = bomba 2, 11 = bomba 3 (00 = sem bomba).
//   bits 9 e 8:      sempre 00 (reservados; outro valor = palavra inválida).
//   VALOR  (8 bits): n do CMP (0 a 100), endereço dos desvios (0x00 a 0x7F)
//                    ou t do WAIT (0 a 255). 8 bits guardam de 0 a 255.
//
// O opcode 0000 é proibido de propósito: a memória zerada (posição vazia)
// vira automaticamente uma palavra inválida.
const uint8_t TAM_MEMORIA = 128;     // posições 0x00 a 0x7F
const uint8_t BITS_PALAVRA = 16;     // W

const uint8_t OP_VAZIO   = 0x0;  // 0000 — inválido
const uint8_t OP_READ    = 0x1;  // 0001
const uint8_t OP_INFO    = 0x2;  // 0010
const uint8_t OP_ON      = 0x3;  // 0011
const uint8_t OP_OFF     = 0x4;  // 0100
const uint8_t OP_LED     = 0x5;  // 0101
const uint8_t OP_LEDOFF  = 0x6;  // 0110
const uint8_t OP_ALARM   = 0x7;  // 0111
const uint8_t OP_SILENCE = 0x8;  // 1000
const uint8_t OP_CMP     = 0x9;  // 1001
const uint8_t OP_JMP     = 0xA;  // 1010
const uint8_t OP_JL      = 0xB;  // 1011
const uint8_t OP_JE      = 0xC;  // 1100
const uint8_t OP_JG      = 0xD;  // 1101
const uint8_t OP_WAIT    = 0xE;  // 1110
const uint8_t OP_HALT    = 0xF;  // 1111

// Nome de cada opcode. A posição na lista É o opcode: MNEMONICO[0x9] = "CMP".
// Serve para o montador achar o opcode a partir do texto e para mostrar
// o nome na tela depois de DECODIFICAR (nunca para executar).
const char* const MNEMONICO[16] = {
  "(vazio)", "READ", "INFO", "ON", "OFF", "LED", "LEDOFF", "ALARM",
  "SILENCE", "CMP", "JMP", "JL", "JE", "JG", "WAIT", "HALT"
};

// Formatos (quais campos cada instrução usa)
const uint8_t FMT_INVALIDO     = 0;   // opcode 0000
const uint8_t FMT_BOMBA        = 1;   // READ, INFO, ON, OFF, LED, LEDOFF, ALARM, SILENCE  -> x
const uint8_t FMT_CMP          = 2;   // CMP x, n
const uint8_t FMT_ENDERECO     = 3;   // JMP, JL, JE, JG  -> a
const uint8_t FMT_TEMPO        = 4;   // WAIT t
const uint8_t FMT_SEM_OPERANDO = 5;   // HALT

const uint8_t TEMPO_MAXIMO_WAIT = 255;   // t de 0 a 255 (x 100 ms = até 25,5 s)


// =====================================================================
// 3b. ISA DE MANUTENÇÃO (modo manutenção — detalhes em documentacao/modo_manutencao.md)
// =====================================================================
// MESMO formato de palavra da CPU (W = 16 bits), outra tabela de opcodes:
//
//    bit: 15 14 13 12 | 11 10  |  9  8 | 7  6  5  4  3  2  1  0
//         [  OPCODE  ] [COLUNA] [ 0 0 ] [         VALOR        ]
//
//   COLUNA (2 bits): 01 = coluna 1 (A0), 10 = coluna 2 (A1), 11 = coluna 3 (A2)
//                    00 = instrução sem coluna.
//   VALOR  (8 bits): n% do SET (0 a 100), número do LED (1 a 6, de baixo
//                    para cima) no LED/LEDOFF, ou t do BEEP (1 a 255 x 100 ms).
//
// Como na CPU, o opcode 0000 é proibido (palavra zerada = inválida).
const uint8_t MOP_VAZIO   = 0x0;  // 0000 — inválido
const uint8_t MOP_SET     = 0x1;  // 0001  SET c, n
const uint8_t MOP_LED     = 0x2;  // 0010  LED c, l
const uint8_t MOP_LEDOFF  = 0x3;  // 0011  LEDOFF c, l
const uint8_t MOP_FILL    = 0x4;  // 0100  FILL c
const uint8_t MOP_CLR     = 0x5;  // 0101  CLR c
const uint8_t MOP_AVISO   = 0x6;  // 0110  AVISO c
const uint8_t MOP_AVISOFF = 0x7;  // 0111  AVISOFF c
const uint8_t MOP_BUZON   = 0x8;  // 1000  BUZON
const uint8_t MOP_BUZOFF  = 0x9;  // 1001  BUZOFF
const uint8_t MOP_BEEP    = 0xA;  // 1010  BEEP t
const uint8_t MOP_ALARME  = 0xB;  // 1011  ALARME
const uint8_t MOP_READ    = 0xC;  // 1100  READ c
const uint8_t MOP_ALL     = 0xD;  // 1101  ALL
const uint8_t MOP_CLRALL  = 0xE;  // 1110  CLRALL
const uint8_t MOP_TESTE   = 0xF;  // 1111  TESTE

// A posição na lista É o opcode: MNEMONICO_MANUT[0x1] = "SET".
const char* const MNEMONICO_MANUT[16] = {
  "(vazio)", "SET", "LED", "LEDOFF", "FILL", "CLR", "AVISO", "AVISOFF",
  "BUZON", "BUZOFF", "BEEP", "ALARME", "READ", "ALL", "CLRALL", "TESTE"
};

// Formatos da manutenção (quais campos cada instrução usa)
const uint8_t MFMT_INVALIDO    = 0;   // opcode 0000
const uint8_t MFMT_COL_NIVEL   = 1;   // SET c, n
const uint8_t MFMT_COL_LED     = 2;   // LED c, l  |  LEDOFF c, l
const uint8_t MFMT_COLUNA      = 3;   // FILL, CLR, AVISO, AVISOFF, READ  -> c
const uint8_t MFMT_TEMPO       = 4;   // BEEP t
const uint8_t MFMT_SEM_OPERANDO = 5;  // BUZON, BUZOFF, ALARME, ALL, CLRALL, TESTE


// =====================================================================
// 4. REGISTRADORES E ESTADO DA CPU SIMULADA
// =====================================================================
// (Estes são os registradores da arquitetura SIMULADA. Eles são variáveis
//  na memória RAM do ATmega2560, que tem os seus próprios registradores
//  de verdade, r0 a r31 — são coisas diferentes.)
uint16_t MEM_PROG[TAM_MEMORIA];   // memória de programa: 128 palavras de 16 bits
uint8_t  PC  = 0;                 // contador de programa: endereço da próxima instrução
uint16_t IR  = 0;                 // registrador de instrução: palavra buscada
int8_t   ACC = 0;                 // acumulador: 8 bits com sinal (complemento de 2, -128 a +127)

uint8_t NIVEL[3]       = { 0, 0, 0 };              // último percentual lido de cada bomba
bool    nivelValido[3] = { false, false, false };  // já houve READ/INFO dessa bomba?

bool FLAG_L = false;            // menor
bool FLAG_Z = false;            // igual (zero)
bool FLAG_G = false;            // maior
bool comparacaoValida = false;  // já houve um CMP?

// Controle da carga e da execução
uint8_t ponteiroCarga  = 0;      // próxima posição livre (= quantas estão ocupadas)
bool    programaPronto = false;  // END terminou sem pendências?

const uint8_t MODO_SEM_PROGRAMA = 0;
const uint8_t MODO_CARGA        = 1;
const uint8_t MODO_PRONTO       = 2;
const uint8_t MODO_PASSO        = 3;   // RUN: uma instrução por STEP
const uint8_t MODO_AUTO         = 4;   // AUTO: execução contínua
const uint8_t MODO_PARADO       = 5;   // depois de HALT, STOP ou erro
const char* const NOME_MODO[6] = {
  "SEM PROGRAMA", "CARGA", "PRONTO (use RUN ou AUTO)",
  "PASSO A PASSO (RUN)", "AUTOMATICO (AUTO)", "PARADO"
};
uint8_t modo = MODO_SEM_PROGRAMA;

const uint8_t PARADA_HALT = 1;
const uint8_t PARADA_STOP = 2;
const uint8_t PARADA_ERRO = 3;
uint8_t motivoParada = 0;

uint8_t enderecoEmExecucao = 0;   // endereço da instrução que está sendo executada

// WAIT sem travar: em vez de delay(), guardamos quando a espera começou
// e o loop() confere o relógio a cada volta, atendendo o Serial no meio.
bool          esperando     = false;
unsigned long inicioEspera  = 0;
unsigned long duracaoEspera = 0;

// Estado das saídas (o que DEVERIA estar ligado). atualizarSaidas() copia
// isto para os pinos. Assim, o estado fica num lugar só.
bool    bombaLigada[3]     = { false, false, false };
bool    preventivoAtivo[3] = { false, false, false };
bool    corretivoAtivo[3]  = { false, false, false };
uint8_t digitoDisplay      = 0;      // 0 = apagado, 1 a 9 = dígito mostrado
bool    buzzerTocando      = false;  // como o buzzer está AGORA

int ultimaLeituraAnalogica[3] = { 0, 0, 0 };   // 0 a 1023, para conferir/calibrar
int nivelForcado[3] = { -1, -1, -1 };          // versão de teste: -1 = usa o potenciômetro

unsigned long ultimaAtualizacaoLcd = 0;        // quando a LCD foi escrita pela última vez

// Modo normal
bool modoNormal = true;                       // true = painel do grupo; false = CPU do trabalho
bool piscaAceso = false;                      // o pisca dos avisos está na parte "aceso"?
int  leituraAceita[3] = { -1000, -1000, -1000 };   // -1000 = nenhuma ainda
unsigned long ultimaVoltaPainel = 0;
unsigned long ultimaImpressaoSerial = 0;      // quando as leituras foram escritas no Serial

int ultimaFileira[3] = { -1, -1, -1 };        // última % mostrada no tempo real (-1 = nenhuma)
unsigned long ultimoReinicioLcd = 0;          // quando a LCD foi reiniciada (contra ruído)

// Modo manutenção: o que o painel DEVERIA mostrar. aplicarPainelManutencao()
// copia isto para os pinos (mesma ideia do atualizarSaidas() da CPU).
bool    modoManutencao = false;               // true = painel parado, obedecendo às instruções
uint8_t ledsManut[3]   = { 0, 0, 0 };         // 6 bits por coluna: bit 0 = LED 1 (verde de baixo) ... bit 5 = LED 6
bool    avisoManut[3]  = { false, false, false };
int     nivelManut[3]  = { -1, -1, -1 };      // % definida por SET; -1 = coluna montada à mão (LED, FILL, CLR...)
bool    buzzerManut    = false;               // BUZON: buzzer ligado direto
bool    alarmeManut    = false;               // avisos piscando + buzzer (ALARME, ou SET deixou as 3 em 100%)
bool    beepAtivo      = false;               // BEEP em andamento
unsigned long inicioBeep  = 0;
unsigned long duracaoBeep = 0;
bool    somManutAgora  = false;               // como o buzzer está AGORA no modo manutenção
bool    lcdManutPendente = true;              // a LCD precisa ser reescrita?
unsigned long ultimaVoltaManut = 0;

// Linha sendo recebida pelo Serial
char    linhaRecebida[TAMANHO_MAX_LINHA + 1];
uint8_t tamanhoLinha = 0;
bool    linhaLongaDemais = false;


// =====================================================================
// DECLARAÇÕES DAS FUNÇÕES
// (A IDE do Arduino criaria sozinha; escrevendo aqui, compila em qualquer lugar.)
// =====================================================================
// Interface serial e comandos
void atenderSerial();
void tratarLinha(char* linha);
void removerComentario(char* texto);
void prepararTexto(char* texto);
char* separarPrimeiraPalavra(char* texto);
bool pegarToken(char*& p, char* destino, uint8_t tamanho);
void pularEspacos(char*& p);
bool fimDosOperandos(char*& p);
bool semOperandos(const char* comando, const char* resto);
void cmdAjuda();
void cmdLoad();
void cmdEnd();
void cmdRun(bool automatico);
void cmdStep();
void cmdStop();
void cmdMem(char* argumentos);
void cmdStatus();
void cmdForcar(char* argumentos);
void cmdGravar(char* argumentos);
// Montador
void montarInstrucao(const char* mnemonico, char* operandos);
int  opcodeDoMnemonico(const char* texto);
uint8_t formatoDoOpcode(uint8_t opcode);
bool lerOperandoBomba(const char* token, uint8_t& bomba);
bool lerOperandoPercentual(const char* token, uint8_t& valor);
bool lerOperandoEndereco(const char* token, uint8_t& endereco);
bool lerOperandoTempo(const char* token, uint8_t& tempo);
bool soDigitos(const char* token);
uint16_t codificar(uint8_t opcode, uint8_t bomba, uint8_t valor);
// Memória
void zerarMemoria();
void gravarNaMemoria(uint16_t palavra);
void consultarMemoria(uint8_t inicio, uint8_t fim);
// UC e ULA
void executarUmaInstrucao();
bool palavraValida(uint8_t opcode, uint8_t bomba, uint8_t reservado, uint8_t valor);
bool destinoCarregado(uint8_t destino);
void ula_comparar(uint8_t nivel, uint8_t n);
void atualizarEspera();
void reiniciarRegistradores();
void pararExecucao(uint8_t motivo);
// Aquisição analógica
uint8_t lerNivelPercentual(uint8_t bomba);
int lerPotenciometro(int pino);
int calcularPorcentagem(int leitura);
// Modo normal (painel do grupo)
void rodarModoNormal();
void entrarModoNormal();
void entrarModoCpu();
void apagarPainel();
int segurarLeitura(int leituraNova, int leituraAnterior);
void mostrarNaColuna(const int pinos[], int porcentagem);
void escreverCabecalhoPainel();
void testeDeMontagem();
void testarColuna(const int pinos[]);
// Saídas
void atualizarSaidas();
void desligarSaidas(bool apagarDisplay);
uint8_t digitoDaFaixa(uint8_t percentual);
bool algumCorretivoAtivo();
void atualizarLcd();
// Erros e impressão
void erroMontagem();
void erroExecucao();
void imprimirHex2(uint8_t valor);
void imprimirBinario(uint16_t valor, uint8_t bits);
void imprimirCampos(uint16_t palavra);
void imprimirInstrucao(uint8_t opcode, uint8_t bomba, uint8_t valor);
void imprimirAcc();
void imprimirComparacao();
void imprimirNiveis();
void imprimirSaidas();
void mostrarRastro(uint8_t endereco, uint8_t opcode, uint8_t bomba, uint8_t valor);
void reiniciarLcd();
// Modo manutenção
bool ehComandoManutencao(const char* palavra);
void entrarModoManutencao();
void rodarModoManutencao();
void ajudaManutencao();
void montarEExecutarManutencao(const char* mnemonico, char* operandos);
int  opcodeManutencao(const char* texto);
uint8_t formatoManutencao(uint8_t opcode);
bool lerNumeroManut(const char* token, int minimo, int maximo, const __FlashStringHelper* nome, uint8_t& valor);
bool palavraManutValida(uint8_t opcode, uint8_t coluna, uint8_t reservado, uint8_t valor);
void executarManutencao(uint16_t palavra);
void definirNivelManut(uint8_t i, uint8_t porcentagem);
uint8_t mascaraDaPorcentagem(int porcentagem);
uint8_t quantosBits(uint8_t mascara);
void limparEstadoManutencao();
void aplicarPainelManutencao();
void escreverLcdManutencao();
void mostrarEstadoManutencao();
void imprimirPainelManut();
void imprimirCamposManut(uint16_t palavra);
void imprimirInstrucaoManut(uint8_t opcode, uint8_t coluna, uint8_t valor);
void imprimirLedsColuna(uint8_t mascara);
void erroManutencao();


// =====================================================================
// SETUP E LOOP
// =====================================================================
void setup() {
  Serial.begin(VELOCIDADE_SERIAL);

  // Todo pino começa como ENTRADA (só "escuta"). Para acender LED ou tocar
  // o buzzer, ele precisa virar SAÍDA. Sem isso, o LED acenderia fraquinho.
  // (A CPU usa esses mesmos pinos: não há pino a mais para configurar.)
  for (uint8_t i = 0; i < 3; i++) pinMode(AVISOS[i], OUTPUT);
  for (uint8_t i = 0; i < LEDS_POR_COLUNA; i++) {
    pinMode(LEDS_COLUNA_1[i], OUTPUT);
    pinMode(LEDS_COLUNA_2[i], OUTPUT);
    pinMode(LEDS_COLUNA_3[i], OUTPUT);
  }
  pinMode(BUZZER, OUTPUT);

  if (USAR_LCD) lcd.begin(16, 2);    // 16 colunas e 2 linhas

  zerarMemoria();
  reiniciarRegistradores();
  desligarSaidas(true);

  Serial.println();
  Serial.println(F("=== TRES BOMBAS - Quinta-feira, Grupo 6 (Arduino Mega 2560) ==="));
  Serial.println(F("MODO NORMAL: painel em tempo real (gire os potenciometros)."));
  Serial.println(F("MANUTENCAO: pausa o tempo real e voce controla o painel por instrucoes (SET 2, 50 | LED 1, 4 | BEEP 5)."));
  Serial.println(F("LOAD, RUN, STATUS...: entram no MODO CPU (a CPU simulada do trabalho)."));
  cmdAjuda();

  // Teste de montagem do painel: enche cada coluna, acende os avisos e dá um bip.
  // Não quer? Apague só esta linha.
  testeDeMontagem();
  entrarModoNormal();
}

// O loop() é curto de propósito: cada volta atende o Serial, confere o
// WAIT e, no modo AUTO, executa UMA instrução. Assim, comandos como STOP,
// MEM e STATUS são atendidos entre uma instrução e outra.
void loop() {
  atenderSerial();               // nos três modos, o Serial é sempre atendido

  // A cada 10 s a LCD é reiniciada: se um ruído embaralhou a tela, ela se recupera.
  if (USAR_LCD && millis() - ultimoReinicioLcd >= REINICIAR_LCD_A_CADA) {
    ultimoReinicioLcd = millis();
    reiniciarLcd();
  }

  if (modoNormal) {
    rodarModoNormal();           // painel em tempo real
    return;                      // "return" sai do loop() aqui; ele recomeça na volta seguinte
  }
  if (modoManutencao) {
    rodarModoManutencao();       // painel parado, obedecendo às instruções de manutenção
    return;
  }

  // ---- MODO CPU ----
  atualizarEspera();
  if (modo == MODO_AUTO && !esperando) {
    executarUmaInstrucao();
  }
  // A LCD é só um "espelho" do estado: é escrita de tempos em tempos,
  // sem delay(), para não atrasar a execução nem o Serial.
  if (USAR_LCD && millis() - ultimaAtualizacaoLcd >= ATUALIZAR_LCD_A_CADA) {
    ultimaAtualizacaoLcd = millis();
    atualizarLcd();
  }
}


// =====================================================================
// 5. INTERFACE SERIAL: receber linha e separar comandos
// =====================================================================

// Junta os caracteres que chegam até aparecer um Enter (\n ou \r).
void atenderSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (linhaLongaDemais) {
        Serial.print(F("  ERRO (linha rejeitada): linha com mais de "));
        Serial.print(TAMANHO_MAX_LINHA);
        Serial.println(F(" caracteres."));
      } else if (tamanhoLinha > 0) {
        linhaRecebida[tamanhoLinha] = '\0';   // marca o fim do texto
        tratarLinha(linhaRecebida);
      }
      tamanhoLinha = 0;
      linhaLongaDemais = false;
    } else if (tamanhoLinha < TAMANHO_MAX_LINHA) {
      linhaRecebida[tamanhoLinha] = c;
      tamanhoLinha++;
    } else {
      linhaLongaDemais = true;   // não cabe: descarta o resto e avisa no Enter
    }
  }
}

// Decide se a linha é um comando do ambiente ou uma instrução para montar.
void tratarLinha(char* linha) {
  Serial.print(F("> "));
  Serial.println(linha);   // eco: mostra no log o que foi recebido

  removerComentario(linha);
  prepararTexto(linha);
  if (linha[0] == '\0') {
    Serial.println(F("  (linha vazia ou so comentario: ignorada, nenhuma posicao ocupada)"));
    return;
  }

  char* resto = separarPrimeiraPalavra(linha);   // linha = 1a palavra; resto = operandos

  // NORMAL (ou SAIR): volta para o painel em tempo real
  if (strcmp(linha, "NORMAL") == 0 || strcmp(linha, "SAIR") == 0) {
    if (semOperandos(linha, resto)) entrarModoNormal();
    return;
  }

  // MANUTENCAO: pausa o tempo real e o painel passa a obedecer às instruções
  if (ehComandoManutencao(linha)) {
    if (semOperandos(linha, resto)) entrarModoManutencao();
    return;
  }

  bool comandoDaCpu =
      strcmp(linha, "LOAD") == 0 || strcmp(linha, "END") == 0 || strcmp(linha, "RUN") == 0 ||
      strcmp(linha, "AUTO") == 0 || strcmp(linha, "STEP") == 0 || strcmp(linha, "*") == 0 ||
      strcmp(linha, "STOP") == 0 || strcmp(linha, "STATUS") == 0 || strcmp(linha, "MEM") == 0 ||
      (VERSAO_DE_TESTE && (strcmp(linha, "FORCAR") == 0 || strcmp(linha, "GRAVAR") == 0));

  // No modo manutenção, as instruções de manutenção vêm primeiro.
  if (modoManutencao) {
    if (strcmp(linha, "AJUDA") == 0 || strcmp(linha, "HELP") == 0) {
      ajudaManutencao();
      return;
    }
    if (strcmp(linha, "ESTADO") == 0 || strcmp(linha, "STATUS") == 0) {
      if (semOperandos(linha, resto)) mostrarEstadoManutencao();
      return;
    }
    if (opcodeManutencao(linha) > 0) {
      montarEExecutarManutencao(linha, resto);
      return;
    }
    if (!comandoDaCpu) {
      erroManutencao();
      Serial.print(F("instrucao de manutencao desconhecida: '"));
      Serial.print(linha);
      Serial.println(F("'. Digite AJUDA (ou SAIR para voltar ao tempo real)."));
      return;
    }
    // LOAD, RUN, MEM...: sai da manutenção e segue para o modo CPU abaixo
  }

  // Um comando do trabalho fora do modo CPU: troca para o modo CPU primeiro.
  if ((modoNormal || modoManutencao) && comandoDaCpu) entrarModoCpu();

  if      (strcmp(linha, "LOAD") == 0)   { if (semOperandos(linha, resto)) cmdLoad(); }
  else if (strcmp(linha, "END") == 0)    { if (semOperandos(linha, resto)) cmdEnd(); }
  else if (strcmp(linha, "RUN") == 0)    { if (semOperandos(linha, resto)) cmdRun(false); }
  else if (strcmp(linha, "AUTO") == 0)   { if (semOperandos(linha, resto)) cmdRun(true); }
  else if (strcmp(linha, "STEP") == 0 || strcmp(linha, "*") == 0) {
    if (semOperandos(linha, resto)) cmdStep();
  }
  else if (strcmp(linha, "STOP") == 0)   { if (semOperandos(linha, resto)) cmdStop(); }
  else if (strcmp(linha, "STATUS") == 0) { if (semOperandos(linha, resto)) cmdStatus(); }
  else if (strcmp(linha, "AJUDA") == 0 || strcmp(linha, "HELP") == 0) { cmdAjuda(); }
  else if (strcmp(linha, "MEM") == 0)    { cmdMem(resto); }
  else if (VERSAO_DE_TESTE && strcmp(linha, "FORCAR") == 0) { cmdForcar(resto); }
  else if (VERSAO_DE_TESTE && strcmp(linha, "GRAVAR") == 0) { cmdGravar(resto); }
  else if (modoNormal) {
    erroMontagem();
    Serial.println(F("no MODO NORMAL so valem comandos. LOAD = programa da CPU; MANUTENCAO = controlar o painel."));
  }
  else if (modo == MODO_CARGA) {
    montarInstrucao(linha, resto);   // durante a carga, o resto é instrução
  }
  else if (opcodeDoMnemonico(linha) > 0) {
    erroMontagem();
    Serial.println(F("instrucoes so podem ser digitadas durante a carga (comece com LOAD)."));
  }
  else {
    erroMontagem();
    Serial.print(F("comando desconhecido: '"));
    Serial.print(linha);
    Serial.println(F("'. Digite AJUDA para ver os comandos."));
  }
}

// ";" começa um comentário que vai até o fim da linha: corta ali.
void removerComentario(char* texto) {
  for (uint8_t i = 0; texto[i] != '\0'; i++) {
    if (texto[i] == ';') {
      texto[i] = '\0';
      return;
    }
  }
}

// Troca TAB por espaço, passa para maiúsculas e tira espaços das pontas.
// Por que maiúsculas? Assim "read 1", "Read 1" e "READ 1" valem igual.
void prepararTexto(char* texto) {
  uint8_t inicio = 0;
  while (texto[inicio] == ' ' || texto[inicio] == '\t') inicio++;
  uint8_t j = 0;
  for (uint8_t i = inicio; texto[i] != '\0'; i++) {
    char c = texto[i];
    if (c == '\t') c = ' ';
    texto[j] = (char)toupper((unsigned char)c);
    j++;
  }
  texto[j] = '\0';
  while (j > 0 && texto[j - 1] == ' ') {   // espaços no fim
    j--;
    texto[j] = '\0';
  }
  // O prefixo de endereço volta a ser "0x" minúsculo (padrão do enunciado),
  // para as mensagens mostrarem 0x80 e não 0X80.
  for (uint8_t i = 0; texto[i] != '\0' && texto[i + 1] != '\0'; i++) {
    bool comecoDePalavra = (i == 0) || texto[i - 1] == ' ' || texto[i - 1] == ',';
    if (comecoDePalavra && texto[i] == '0' && texto[i + 1] == 'X') texto[i + 1] = 'x';
  }
}

// Corta o texto na primeira palavra e devolve onde começa o resto.
char* separarPrimeiraPalavra(char* texto) {
  char* p = texto;
  while (*p != '\0' && *p != ' ') p++;
  if (*p == ' ') {
    *p = '\0';
    p++;
    while (*p == ' ') p++;
  }
  return p;
}

// Copia o próximo "pedaço" (até espaço, vírgula ou fim) para destino.
// "char*& p": a função anda com o ponteiro p de quem chamou (o & faz isso).
bool pegarToken(char*& p, char* destino, uint8_t tamanho) {
  pularEspacos(p);
  uint8_t n = 0;
  bool grandeDemais = false;
  while (*p != '\0' && *p != ' ' && *p != ',') {
    if (n < tamanho - 1) {
      destino[n] = *p;
      n++;
    } else {
      grandeDemais = true;
    }
    p++;
  }
  destino[n] = '\0';
  if (grandeDemais) {
    destino[0] = '?';   // vira um operando inválido de propósito
    destino[1] = '\0';
  }
  return n > 0;
}

void pularEspacos(char*& p) {
  while (*p == ' ') p++;
}

// true se não sobrou nada depois dos operandos esperados.
bool fimDosOperandos(char*& p) {
  pularEspacos(p);
  return *p == '\0';
}

bool semOperandos(const char* comando, const char* resto) {
  if (resto[0] == '\0') return true;
  erroMontagem();
  Serial.print(F("o comando "));
  Serial.print(comando);
  Serial.println(F(" nao recebe operandos."));
  return false;
}


// =====================================================================
// 6. COMANDOS DO AMBIENTE
// =====================================================================
void cmdAjuda() {
  Serial.println(F("Modos: NORMAL (tempo real) | MANUTENCAO (pausa e controla o painel; AJUDA la dentro lista as instrucoes)"));
  Serial.println(F("Comandos: LOAD, END, RUN, STEP ou *, AUTO, STOP, MEM, MEM 0x00 0x0F, STATUS, AJUDA, NORMAL"));
  Serial.println(F("Instrucoes (so durante a carga): READ x | INFO x | ON x | OFF x | LED x | LEDOFF x"));
  Serial.println(F("  ALARM x | SILENCE x | CMP x, n | JMP a | JL a | JE a | JG a | WAIT t | HALT"));
  Serial.println(F("  x = bomba 1 a 3; n = 0 a 100; a = 0x00 a 0x7F; t = 0 a 255 (x 100 ms); ';' = comentario"));
  if (VERSAO_DE_TESTE) {
    Serial.println(F("Teste: FORCAR x n (nivel fixo em n%), FORCAR x OFF (volta ao potenciometro),"));
    Serial.println(F("  GRAVAR 0xNN <16 bits> (corrompe uma palavra de proposito)"));
  }
}

// LOAD: começa uma carga nova do zero.
void cmdLoad() {
  modo = MODO_CARGA;
  esperando = false;
  zerarMemoria();
  ponteiroCarga = 0;
  programaPronto = false;
  reiniciarRegistradores();
  desligarSaidas(true);
  Serial.println(F("  LOAD: execucao interrompida, saidas desligadas, display apagado."));
  Serial.println(F("  Memoria zerada (128 posicoes). Carga comeca em 0x00. Digite as instrucoes e END."));
}

// END: fecha a carga e confere se todo desvio aponta para posição carregada.
void cmdEnd() {
  if (modo != MODO_CARGA) {
    erroMontagem();
    Serial.println(F("END so pode ser usado durante a carga (depois de LOAD)."));
    return;
  }
  if (ponteiroCarga == 0) {
    erroMontagem();
    Serial.println(F("nenhuma instrucao carregada. Digite instrucoes antes do END."));
    return;
  }

  // Confere os destinos olhando as PALAVRAS na memória (não o texto).
  uint8_t pendencias = 0;
  for (uint8_t i = 0; i < ponteiroCarga; i++) {
    uint8_t opcode  = (MEM_PROG[i] >> 12) & 0x0F;
    uint8_t destino = MEM_PROG[i] & 0xFF;
    if (formatoDoOpcode(opcode) == FMT_ENDERECO && destino >= ponteiroCarga) {
      Serial.print(F("  PENDENCIA: em "));
      imprimirHex2(i);
      Serial.print(F(" ("));
      Serial.print(MNEMONICO[opcode]);
      Serial.print(' ');
      imprimirHex2(destino);
      Serial.println(F(") o destino nao esta carregado."));
      pendencias++;
    }
  }

  if (pendencias > 0) {
    Serial.println(F("  END recusado: corrija as pendencias (a carga continua aberta) ou recomece com LOAD."));
    return;
  }

  programaPronto = true;
  modo = MODO_PRONTO;
  Serial.print(F("  END: carga finalizada com "));
  Serial.print(ponteiroCarga);
  Serial.print(F(" instrucao(oes), de 0x00 a "));
  imprimirHex2(ponteiroCarga - 1);
  Serial.println(F(". Use RUN (passo a passo) ou AUTO."));
}

// RUN e AUTO: começam do 0x00 com tudo zerado.
void cmdRun(bool automatico) {
  if (modo == MODO_CARGA) {
    erroMontagem();
    Serial.println(F("a carga ainda esta aberta: finalize com END."));
    return;
  }
  if (!programaPronto) {
    erroMontagem();
    Serial.println(F("nenhum programa pronto. Use LOAD, digite as instrucoes e END."));
    return;
  }
  reiniciarRegistradores();
  desligarSaidas(true);
  esperando = false;
  motivoParada = 0;
  if (automatico) {
    modo = MODO_AUTO;
    Serial.println(F("  AUTO: execucao continua a partir de 0x00 (STOP cancela)."));
  } else {
    modo = MODO_PASSO;
    Serial.println(F("  RUN: modo passo a passo a partir de 0x00. Envie STEP ou * para cada instrucao."));
  }
}

void cmdStep() {
  if (modo == MODO_PARADO) {
    Serial.println(F("  STEP ignorado: o programa esta parado (HALT, STOP ou erro). Use RUN ou AUTO."));
    return;
  }
  if (modo != MODO_PASSO) {
    Serial.println(F("  STEP ignorado: nao ha programa em modo passo a passo (use RUN)."));
    return;
  }
  if (esperando) {
    Serial.println(F("  STEP rejeitado: WAIT em andamento. Espere terminar (ou use STOP)."));
    return;
  }
  executarUmaInstrucao();
}

void cmdStop() {
  if (modo == MODO_PASSO || modo == MODO_AUTO) {
    desligarSaidas(false);
    pararExecucao(PARADA_STOP);
    Serial.println(F("  STOP: execucao cancelada e saidas desligadas. Use RUN ou AUTO para recomecar."));
  } else {
    Serial.println(F("  STOP: nada em execucao."));
  }
}

// MEM            -> as 128 posições
// MEM 0x00 0x0F  -> só o intervalo (inclui as duas pontas)
void cmdMem(char* argumentos) {
  char token1[8];
  char token2[8];
  char* p = argumentos;
  if (!pegarToken(p, token1, sizeof(token1))) {
    consultarMemoria(0x00, TAM_MEMORIA - 1);
    return;
  }
  pularEspacos(p);
  if (*p == ',') p++;   // aceita "MEM 0x00, 0x0F" também
  if (!pegarToken(p, token2, sizeof(token2)) || !fimDosOperandos(p)) {
    erroMontagem();
    Serial.println(F("use MEM (tudo) ou MEM 0xINICIO 0xFIM."));
    return;
  }
  uint8_t inicio, fim;
  if (!lerOperandoEndereco(token1, inicio)) return;
  if (!lerOperandoEndereco(token2, fim)) return;
  if (inicio > fim) {
    erroMontagem();
    Serial.println(F("intervalo invertido: o inicio precisa ser menor ou igual ao fim."));
    return;
  }
  consultarMemoria(inicio, fim);
}

void cmdStatus() {
  Serial.println(F("  ---- STATUS ----"));
  Serial.print(F("  Modo: "));
  Serial.print(NOME_MODO[modo]);
  if (modo == MODO_PARADO) {
    if (motivoParada == PARADA_HALT) Serial.print(F(" (HALT)"));
    if (motivoParada == PARADA_STOP) Serial.print(F(" (STOP)"));
    if (motivoParada == PARADA_ERRO) Serial.print(F(" (ERRO)"));
  }
  if (esperando) {
    Serial.print(F(" | WAIT em andamento, faltam "));
    Serial.print(duracaoEspera - (millis() - inicioEspera));
    Serial.print(F(" ms"));
  }
  Serial.println();

  Serial.print(F("  Memoria: "));
  Serial.print(ponteiroCarga);
  Serial.print(F(" de 128 posicoes ocupadas"));
  if (ponteiroCarga > 0) {
    Serial.print(F(" (0x00 a "));
    imprimirHex2(ponteiroCarga - 1);
    Serial.print(')');
  }
  Serial.println(programaPronto ? F(", carga finalizada") : F(", carga nao finalizada"));

  Serial.print(F("  PC="));
  imprimirHex2(PC);
  Serial.print(F("  IR="));
  imprimirBinario(IR, BITS_PALAVRA);
  Serial.println();
  Serial.print(F("  "));
  imprimirAcc();
  Serial.print(F("  "));
  imprimirComparacao();
  Serial.println();
  Serial.print(F("  "));
  imprimirNiveis();
  Serial.println();
  Serial.print(F("  "));
  imprimirSaidas();
  Serial.println();
}

// FORCAR x n  -> as leituras da bomba x passam a dar n% (teste 4.6)
// FORCAR x OFF -> volta a ler o potenciômetro
void cmdForcar(char* argumentos) {
  char token1[8];
  char token2[8];
  char* p = argumentos;
  if (!pegarToken(p, token1, sizeof(token1)) || !pegarToken(p, token2, sizeof(token2)) || !fimDosOperandos(p)) {
    erroMontagem();
    Serial.println(F("use FORCAR x n (0 a 100) ou FORCAR x OFF."));
    return;
  }
  uint8_t bomba;
  if (!lerOperandoBomba(token1, bomba)) return;
  if (strcmp(token2, "OFF") == 0) {
    nivelForcado[bomba - 1] = -1;
    Serial.print(F("  TESTE: bomba "));
    Serial.print(bomba);
    Serial.println(F(" volta a usar o potenciometro."));
    return;
  }
  uint8_t valor;
  if (!lerOperandoPercentual(token2, valor)) return;
  nivelForcado[bomba - 1] = valor;
  Serial.print(F("  TESTE: leituras da bomba "));
  Serial.print(bomba);
  Serial.print(F(" vao dar "));
  Serial.print(valor);
  Serial.println(F("% (dado de teste controlado)."));
}

// GRAVAR 0xNN bbbbbbbbbbbbbbbb -> troca a palavra de uma posição JÁ carregada
// (teste 4.8: provar que a UC detecta palavra inválida).
void cmdGravar(char* argumentos) {
  char token1[8];
  char token2[20];
  char* p = argumentos;
  if (!pegarToken(p, token1, sizeof(token1)) || !pegarToken(p, token2, sizeof(token2)) || !fimDosOperandos(p)) {
    erroMontagem();
    Serial.println(F("use GRAVAR 0xNN seguido de 16 bits (ex.: GRAVAR 0x01 0000000000000000)."));
    return;
  }
  if (modo == MODO_AUTO) {
    erroMontagem();
    Serial.println(F("pare a execucao (STOP) antes de usar GRAVAR."));
    return;
  }
  uint8_t endereco;
  if (!lerOperandoEndereco(token1, endereco)) return;
  if (endereco >= ponteiroCarga) {
    erroMontagem();
    Serial.println(F("GRAVAR so altera posicoes ja carregadas."));
    return;
  }
  if (strlen(token2) != BITS_PALAVRA) {
    erroMontagem();
    Serial.println(F("a palavra precisa ter exatamente 16 bits (0 e 1)."));
    return;
  }
  uint16_t palavra = 0;
  for (uint8_t i = 0; i < BITS_PALAVRA; i++) {
    if (token2[i] != '0' && token2[i] != '1') {
      erroMontagem();
      Serial.println(F("a palavra so pode ter 0 e 1."));
      return;
    }
    palavra = (palavra << 1) | (uint16_t)(token2[i] - '0');   // empurra um bit por vez
  }
  MEM_PROG[endereco] = palavra;
  Serial.print(F("  TESTE: palavra em "));
  imprimirHex2(endereco);
  Serial.print(F(" trocada para "));
  imprimirBinario(palavra, BITS_PALAVRA);
  Serial.println(F(" (corrupcao proposital)."));
}


// =====================================================================
// 7. MONTADOR: texto assembly -> palavra binária
// =====================================================================
void montarInstrucao(const char* mnemonico, char* operandos) {
  int opcode = opcodeDoMnemonico(mnemonico);
  if (opcode <= 0) {
    erroMontagem();
    Serial.print(F("mnemonico desconhecido: '"));
    Serial.print(mnemonico);
    Serial.println(F("'."));
    return;
  }
  if (ponteiroCarga >= TAM_MEMORIA) {
    erroMontagem();
    Serial.println(F("memoria cheia: as 128 posicoes (0x00 a 0x7F) ja estao ocupadas."));
    return;
  }

  char token1[8];
  char token2[8];
  char* p = operandos;
  uint8_t bomba = 0;
  uint8_t valor = 0;

  switch (formatoDoOpcode(opcode)) {
    case FMT_BOMBA:                                   // ex.: ON 2
      if (!pegarToken(p, token1, sizeof(token1))) {
        erroMontagem();
        Serial.print(mnemonico);
        Serial.println(F(" precisa de 1 operando: a bomba (1, 2 ou 3)."));
        return;
      }
      if (!fimDosOperandos(p)) {
        erroMontagem();
        Serial.println(F("excesso de operandos."));
        return;
      }
      if (!lerOperandoBomba(token1, bomba)) return;
      break;

    case FMT_CMP:                                     // ex.: CMP 1, 30
      if (!pegarToken(p, token1, sizeof(token1))) {
        erroMontagem();
        Serial.println(F("CMP precisa de 2 operandos: CMP x, n."));
        return;
      }
      pularEspacos(p);
      if (*p != ',') {
        erroMontagem();
        if (*p == '\0') Serial.println(F("falta o operando n: use CMP x, n."));
        else            Serial.println(F("separe os operandos de CMP com virgula: CMP x, n."));
        return;
      }
      p++;   // pula a vírgula
      if (!pegarToken(p, token2, sizeof(token2))) {
        erroMontagem();
        Serial.println(F("falta o operando n: use CMP x, n."));
        return;
      }
      if (!fimDosOperandos(p)) {
        erroMontagem();
        Serial.println(F("excesso de operandos."));
        return;
      }
      if (!lerOperandoBomba(token1, bomba)) return;
      if (!lerOperandoPercentual(token2, valor)) return;
      break;

    case FMT_ENDERECO:                                // ex.: JL 0x05
      if (!pegarToken(p, token1, sizeof(token1))) {
        erroMontagem();
        Serial.print(mnemonico);
        Serial.println(F(" precisa de 1 operando: o endereco (0x00 a 0x7F)."));
        return;
      }
      if (!fimDosOperandos(p)) {
        erroMontagem();
        Serial.println(F("excesso de operandos."));
        return;
      }
      if (!lerOperandoEndereco(token1, valor)) return;
      break;

    case FMT_TEMPO:                                   // ex.: WAIT 5
      if (!pegarToken(p, token1, sizeof(token1))) {
        erroMontagem();
        Serial.println(F("WAIT precisa de 1 operando: t (0 a 255, em unidades de 100 ms)."));
        return;
      }
      if (!fimDosOperandos(p)) {
        erroMontagem();
        Serial.println(F("excesso de operandos."));
        return;
      }
      if (!lerOperandoTempo(token1, valor)) return;
      break;

    case FMT_SEM_OPERANDO:                            // HALT
      if (!fimDosOperandos(p)) {
        erroMontagem();
        Serial.println(F("excesso de operandos: HALT nao recebe operandos."));
        return;
      }
      break;
  }

  gravarNaMemoria(codificar(opcode, bomba, valor));
}

// Procura o texto na tabela MNEMONICO. Devolve o opcode, ou -1 se não achar.
int opcodeDoMnemonico(const char* texto) {
  for (uint8_t op = 1; op < 16; op++) {
    if (strcmp(texto, MNEMONICO[op]) == 0) return op;
  }
  return -1;
}

uint8_t formatoDoOpcode(uint8_t opcode) {
  if (opcode >= OP_READ && opcode <= OP_SILENCE) return FMT_BOMBA;
  if (opcode == OP_CMP)                          return FMT_CMP;
  if (opcode >= OP_JMP && opcode <= OP_JG)       return FMT_ENDERECO;
  if (opcode == OP_WAIT)                         return FMT_TEMPO;
  if (opcode == OP_HALT)                         return FMT_SEM_OPERANDO;
  return FMT_INVALIDO;
}

bool soDigitos(const char* token) {
  if (token[0] == '\0') return false;
  for (uint8_t i = 0; token[i] != '\0'; i++) {
    if (!isdigit((unsigned char)token[i])) return false;
  }
  return true;
}

bool lerOperandoBomba(const char* token, uint8_t& bomba) {
  if (!soDigitos(token)) {
    erroMontagem();
    Serial.print(F("operando de bomba invalido: '"));
    Serial.print(token);
    Serial.println(F("' (use 1, 2 ou 3)."));
    return false;
  }
  if (strlen(token) != 1 || token[0] < '1' || token[0] > '3') {
    erroMontagem();
    Serial.print(F("bomba inexistente: "));
    Serial.print(token);
    Serial.println(F(" (so existem as bombas 1, 2 e 3)."));
    return false;
  }
  bomba = (uint8_t)(token[0] - '0');   // '2' - '0' = 2
  return true;
}

bool lerOperandoPercentual(const char* token, uint8_t& valor) {
  if (!soDigitos(token)) {
    erroMontagem();
    Serial.print(F("operando invalido: '"));
    Serial.print(token);
    Serial.println(F("' (n deve ser inteiro de 0 a 100)."));
    return false;
  }
  if (strlen(token) > 3 || atoi(token) > 100) {
    erroMontagem();
    Serial.print(F("operando fora da faixa: "));
    Serial.print(token);
    Serial.println(F(" (n deve ser de 0 a 100)."));
    return false;
  }
  valor = (uint8_t)atoi(token);
  return true;
}

// Endereço precisa vir em hexadecimal com 0x: 0x05, 0x7F...
bool lerOperandoEndereco(const char* token, uint8_t& endereco) {
  if (token[0] != '0' || token[1] != 'x') {
    erroMontagem();
    if (soDigitos(token)) {
      Serial.print(F("endereco sem 0x: '"));
      Serial.print(token);
      Serial.println(F("' (enderecos sao em hexadecimal, ex.: 0x05)."));
    } else {
      Serial.print(F("endereco invalido: '"));
      Serial.print(token);
      Serial.println(F("' (use 0x00 a 0x7F)."));
    }
    return false;
  }
  const char* digitos = token + 2;   // pula o "0X"
  uint8_t quantos = strlen(digitos);
  for (uint8_t i = 0; i < quantos; i++) {
    if (!isxdigit((unsigned char)digitos[i])) quantos = 0;   // achou algo que não é hexa
  }
  if (quantos == 0) {
    erroMontagem();
    Serial.print(F("endereco invalido: '"));
    Serial.print(token);
    Serial.println(F("' (depois do 0x vem 1 ou 2 digitos hexadecimais)."));
    return false;
  }
  long numero = strtol(digitos, NULL, 16);   // base 16 = hexadecimal
  if (quantos > 2 || numero > 0x7F) {
    erroMontagem();
    Serial.print(F("endereco fora da faixa: "));
    Serial.print(token);
    Serial.println(F(" (a memoria vai de 0x00 a 0x7F)."));
    return false;
  }
  endereco = (uint8_t)numero;
  return true;
}

bool lerOperandoTempo(const char* token, uint8_t& tempo) {
  if (!soDigitos(token)) {
    erroMontagem();
    Serial.print(F("operando invalido: '"));
    Serial.print(token);
    Serial.println(F("' (t deve ser inteiro de 0 a 255)."));
    return false;
  }
  if (strlen(token) > 3 || atoi(token) > TEMPO_MAXIMO_WAIT) {
    erroMontagem();
    Serial.print(F("operando fora da faixa: "));
    Serial.print(token);
    Serial.println(F(" (t vai de 0 a 255, ou seja, ate 25,5 s)."));
    return false;
  }
  tempo = (uint8_t)atoi(token);
  return true;
}

// Monta a palavra: cada campo é empurrado (<<) para a sua posição e
// juntado com OU (|). Ex.: CMP 1, 30 -> 1001 01 00 00011110.
uint16_t codificar(uint8_t opcode, uint8_t bomba, uint8_t valor) {
  return ((uint16_t)opcode << 12) | ((uint16_t)bomba << 10) | valor;
}


// =====================================================================
// 8. MEMÓRIA DE PROGRAMA
// =====================================================================
void zerarMemoria() {
  for (uint8_t i = 0; i < TAM_MEMORIA; i++) MEM_PROG[i] = 0;
}

// Grava na próxima posição livre e mostra a confirmação.
void gravarNaMemoria(uint16_t palavra) {
  MEM_PROG[ponteiroCarga] = palavra;
  Serial.print(F("  "));
  imprimirHex2(ponteiroCarga);
  Serial.print(F(" | "));
  imprimirBinario(palavra, BITS_PALAVRA);
  Serial.print(F("   "));
  imprimirCampos(palavra);
  Serial.println(F("  gravada"));
  ponteiroCarga++;
}

// Tabela END | PALAVRA. Mostra só os bits guardados (nada de mnemônico).
void consultarMemoria(uint8_t inicio, uint8_t fim) {
  Serial.println(F("  END  | PALAVRA BINARIA (W = 16 bits)"));
  Serial.println(F("  -----+---------------------------"));
  for (uint16_t e = inicio; e <= fim; e++) {   // uint16_t: com uint8_t, fim = 0x7F daria certo, mas evita surpresa
    Serial.print(F("  "));
    imprimirHex2((uint8_t)e);
    Serial.print(F(" | "));
    imprimirBinario(MEM_PROG[e], BITS_PALAVRA);
    Serial.println();
  }
  Serial.print(F("  Ocupacao: "));
  Serial.print(ponteiroCarga);
  Serial.print(F(" de 128 posicoes ("));
  Serial.print((unsigned int)ponteiroCarga * BITS_PALAVRA);
  Serial.print(F(" de 2048 bits). "));
  if (ponteiroCarga == 0) {
    Serial.println(F("Nenhuma posicao carregada."));
  } else {
    Serial.print(F("Carregado: 0x00 a "));
    imprimirHex2(ponteiroCarga - 1);
    Serial.println(programaPronto ? F(" (carga finalizada).") : F(" (carga aberta)."));
  }
}


// =====================================================================
// 9. UC (BUSCA, DECODIFICAÇÃO, EXECUÇÃO) E ULA
// =====================================================================
void executarUmaInstrucao() {
  // ---- BUSCA ----
  enderecoEmExecucao = PC;
  if (PC >= ponteiroCarga) {
    erroExecucao();
    Serial.print(F("PC="));
    imprimirHex2(PC);
    Serial.println(F(" aponta para posicao nao carregada (o programa passou do fim sem HALT)."));
    return;
  }
  IR = MEM_PROG[PC];

  // ---- DECODIFICAÇÃO: só operações de bits sobre o IR ----
  // ">>" empurra os bits para a direita; "&" (E bit a bit) com uma
  // máscara deixa só os bits do campo. Ex.: (IR >> 12) & 0x0F = bits 15..12.
  uint8_t opcode    = (IR >> 12) & 0x0F;   // 4 bits
  uint8_t bomba     = (IR >> 10) & 0x03;   // 2 bits
  uint8_t reservado = (IR >> 8)  & 0x03;   // 2 bits (devem ser 00)
  uint8_t valor     =  IR        & 0xFF;   // 8 bits

  if (!palavraValida(opcode, bomba, reservado, valor)) {
    erroExecucao();
    Serial.print(F("palavra invalida "));
    imprimirBinario(IR, BITS_PALAVRA);
    if (opcode == OP_VAZIO) Serial.println(F(" (opcode 0000 nao existe)."));
    else                    Serial.println(F(" (campos fora do formato da instrucao)."));
    return;
  }

  // ---- EXECUÇÃO ----
  uint8_t proximoPC = PC + 1;    // padrão: a instrução seguinte
  uint8_t i = bomba - 1;         // bomba 1 -> posição 0 nas listas
  bool parar = false;

  switch (opcode) {
    case OP_READ:
      NIVEL[i] = lerNivelPercentual(bomba);
      nivelValido[i] = true;
      ACC = (int8_t)NIVEL[i];
      break;

    case OP_INFO:
      NIVEL[i] = lerNivelPercentual(bomba);
      nivelValido[i] = true;
      ACC = (int8_t)NIVEL[i];
      digitoDisplay = digitoDaFaixa(NIVEL[i]);
      atualizarSaidas();
      Serial.print(F("  INFO: bomba "));
      Serial.print(bomba);
      Serial.print(F(" = "));
      Serial.print(NIVEL[i]);
      Serial.print(F("% -> digito "));
      Serial.print(digitoDisplay);
      Serial.println(F(" no display (LCD)"));
      break;

    case OP_ON:      bombaLigada[i] = true;      atualizarSaidas(); break;
    case OP_OFF:     bombaLigada[i] = false;     atualizarSaidas(); break;
    case OP_LED:     preventivoAtivo[i] = true;  atualizarSaidas(); break;
    case OP_LEDOFF:  preventivoAtivo[i] = false; atualizarSaidas(); break;

    case OP_ALARM:
      corretivoAtivo[i] = true;
      atualizarSaidas();
      Serial.print(F("  ALARME CORRETIVO: bomba "));
      Serial.print(bomba);
      Serial.println(F(" (buzzer ligado)"));
      break;

    case OP_SILENCE:
      corretivoAtivo[i] = false;
      atualizarSaidas();
      Serial.print(F("  SILENCE: corretiva da bomba "));
      Serial.print(bomba);
      Serial.print(F(" desativada; buzzer "));
      Serial.println(algumCorretivoAtivo() ? F("continua ligado (ainda ha corretiva ativa)") : F("desligado"));
      break;

    case OP_CMP:
      // CMP usa o ÚLTIMO nível lido; não faz leitura nova.
      if (!nivelValido[i]) {
        erroExecucao();
        Serial.print(F("CMP sem leitura valida da bomba "));
        Serial.print(bomba);
        Serial.println(F(" (use READ ou INFO antes)."));
        return;
      }
      ula_comparar(NIVEL[i], valor);
      break;

    case OP_JMP:
      if (!destinoCarregado(valor)) return;
      proximoPC = valor;
      break;

    case OP_JL:
    case OP_JE:
    case OP_JG: {
      if (!comparacaoValida) {
        erroExecucao();
        Serial.println(F("desvio condicional sem comparacao valida (use CMP antes)."));
        return;
      }
      bool condicao = (opcode == OP_JL && FLAG_L) ||
                      (opcode == OP_JE && FLAG_Z) ||
                      (opcode == OP_JG && FLAG_G);
      if (condicao) {                      // verdadeiro: desvia
        if (!destinoCarregado(valor)) return;
        proximoPC = valor;
      }                                    // falso: segue para PC + 1
      break;
    }

    case OP_WAIT:
      esperando     = true;
      inicioEspera  = millis();
      duracaoEspera = (unsigned long)valor * 100;   // t x 100 ms
      break;

    case OP_HALT:
      parar = true;
      proximoPC = PC;          // fica parado no HALT
      break;
  }

  PC = proximoPC;              // ---- ATUALIZA O PC ----
  if (parar) pararExecucao(PARADA_HALT);
  mostrarRastro(enderecoEmExecucao, opcode, bomba, valor);
  if (parar) {
    Serial.println(F("  HALT: programa encerrado normalmente (saidas mantidas). Use RUN ou AUTO para executar de novo."));
  }
}

// Confere se os campos combinam com o formato do opcode.
bool palavraValida(uint8_t opcode, uint8_t bomba, uint8_t reservado, uint8_t valor) {
  if (reservado != 0) return false;
  switch (formatoDoOpcode(opcode)) {
    case FMT_BOMBA:        return bomba != 0 && valor == 0;
    case FMT_CMP:          return bomba != 0 && valor <= 100;
    case FMT_ENDERECO:     return bomba == 0 && valor <= 0x7F;
    case FMT_TEMPO:        return bomba == 0;
    case FMT_SEM_OPERANDO: return bomba == 0 && valor == 0;
  }
  return false;   // FMT_INVALIDO (opcode 0000)
}

bool destinoCarregado(uint8_t destino) {
  if (destino < ponteiroCarga) return true;
  erroExecucao();
  Serial.print(F("desvio para "));
  imprimirHex2(destino);
  Serial.println(F(", que nao esta carregado."));
  return false;
}

// ULA: ACC = nível - n, e acende exatamente um indicador.
void ula_comparar(uint8_t nivel, uint8_t n) {
  int diferenca = (int)nivel - (int)n;      // de -100 a +100: cabe em 8 bits com sinal
  ACC = (int8_t)diferenca;
  FLAG_L = (diferenca < 0);
  FLAG_Z = (diferenca == 0);
  FLAG_G = (diferenca > 0);
  comparacaoValida = true;
}

// Chamado a cada volta do loop(): termina o WAIT quando o tempo passa.
// "millis() - inicio" continua certo mesmo quando o relógio volta ao zero.
void atualizarEspera() {
  if (esperando && (millis() - inicioEspera >= duracaoEspera)) {
    esperando = false;
    if (modo == MODO_PASSO) {
      Serial.println(F("  WAIT concluido. Envie STEP ou * para continuar."));
    } else {
      Serial.println(F("  WAIT concluido."));
    }
  }
}

void reiniciarRegistradores() {
  PC = 0;
  IR = 0;
  ACC = 0;
  for (uint8_t i = 0; i < 3; i++) {
    NIVEL[i] = 0;
    nivelValido[i] = false;
  }
  FLAG_L = false;
  FLAG_Z = false;
  FLAG_G = false;
  comparacaoValida = false;
}

void pararExecucao(uint8_t motivo) {
  modo = MODO_PARADO;
  motivoParada = motivo;
  esperando = false;
}


// =====================================================================
// 10. AQUISIÇÃO ANALÓGICA
// =====================================================================
// Usada pelo READ e pelo INFO da CPU: média das leituras -> percentual.
uint8_t lerNivelPercentual(uint8_t bomba) {
  uint8_t i = bomba - 1;
  if (VERSAO_DE_TESTE && nivelForcado[i] >= 0) {
    return (uint8_t)nivelForcado[i];   // dado de teste controlado (FORCAR)
  }
  int leitura = lerPotenciometro(POTENCIOMETROS[i]);
  ultimaLeituraAnalogica[i] = leitura;
  return (uint8_t)calcularPorcentagem(leitura);
}

// Lê o potenciômetro várias vezes e devolve a MÉDIA (0 a 1023).
// Por que a média? A leitura sempre "treme" um pouco por causa de ruído.
int lerPotenciometro(int pino) {
  analogRead(pino);   // 1a leitura descartada: o conversor acabou de trocar de pino
  long soma = 0;
  for (uint8_t k = 0; k < QUANTAS_LEITURAS; k++) {
    soma += analogRead(pino);
  }
  return (int)(soma / QUANTAS_LEITURAS);
}

// Percentual = regra de três entre LEITURA_VAZIO (0%) e LEITURA_CHEIO (100%),
// cortando a parte decimal; constrain() trava o resultado entre 0 e 100.
// Ex.: leitura 512 -> (512 - 10) x 100 / 1003 = 50,05 -> 50%.
int calcularPorcentagem(int leitura) {
  int porcentagem = map(leitura, LEITURA_VAZIO, LEITURA_CHEIO, 0, 100);
  return constrain(porcentagem, 0, 100);
}


// =====================================================================
// 10b. MODO NORMAL: o painel do grupo (colunas, avisos, buzzer, LCD)
// =====================================================================
// Roda a cada volta do loop(), mas só trabalha a cada 200 ms (millis(),
// sem delay()), para o Serial continuar sendo atendido o tempo todo.
void rodarModoNormal() {
  if (millis() - ultimaVoltaPainel < ATUALIZAR_PAINEL_A_CADA) return;
  ultimaVoltaPainel = millis();

  // 1) LER e passar pela zona morta; 2) CONVERTER para porcentagem
  int leituraCrua[3];   // o que o potenciômetro mandou agora (0 a 1023)
  int fileira[3];       // porcentagem já com a zona morta (0 a 100)
  for (uint8_t i = 0; i < 3; i++) {
    leituraCrua[i] = lerPotenciometro(POTENCIOMETROS[i]);
    leituraAceita[i] = segurarLeitura(leituraCrua[i], leituraAceita[i]);
    fileira[i] = calcularPorcentagem(leituraAceita[i]);
    ultimaFileira[i] = fileira[i];   // guardada para o modo manutenção "congelar" o painel
  }

  // 3) LCD: linha de baixo com as 3 porcentagens (sempre 16 caracteres)
  if (USAR_LCD) {
    char linha[17];
    snprintf(linha, sizeof(linha), "%3d%%  %3d%%  %3d%%", fileira[0], fileira[1], fileira[2]);
    lcd.setCursor(0, 1);
    lcd.print(linha);
  }

  // 4) COLUNAS DE LED
  mostrarNaColuna(LEDS_COLUNA_1, fileira[0]);
  mostrarNaColuna(LEDS_COLUNA_2, fileira[1]);
  mostrarNaColuna(LEDS_COLUNA_3, fileira[2]);

  // 5) AVISOS E BUZZER
  bool cheia[3];
  for (uint8_t i = 0; i < 3; i++) cheia[i] = (fileira[i] == 100);
  if (cheia[0] && cheia[1] && cheia[2]) {      // as 3 cheias: pisca e apita
    piscaAceso = !piscaAceso;
    for (uint8_t i = 0; i < 3; i++) digitalWrite(AVISOS[i], piscaAceso ? HIGH : LOW);
    if (piscaAceso) tone(BUZZER, SOM_DO_BUZZER);
    else            noTone(BUZZER);
  } else {                                     // cada aviso mostra a sua fileira
    piscaAceso = false;
    noTone(BUZZER);
    for (uint8_t i = 0; i < 3; i++) digitalWrite(AVISOS[i], cheia[i] ? HIGH : LOW);
  }

  // 6) SERIAL: leitura de cada potenciômetro (0 a 1023) e a porcentagem.
  //    Ex.: A0=1023 A1= 512 A2=   0 | F1=100% F2= 50% F3=  0%
  //    %4d e %3d reservam sempre 4 e 3 posições, então as colunas ficam
  //    alinhadas uma embaixo da outra, fáceis de comparar.
  if (millis() - ultimaImpressaoSerial >= MOSTRAR_SERIAL_A_CADA) {
    ultimaImpressaoSerial = millis();
    char texto[60];
    snprintf(texto, sizeof(texto), "A0=%4d A1=%4d A2=%4d | F1=%3d%% F2=%3d%% F3=%3d%%",
             leituraCrua[0], leituraCrua[1], leituraCrua[2], fileira[0], fileira[1], fileira[2]);
    Serial.println(texto);
  }
}

// Volta para o painel do grupo. Se a CPU estava executando, ela para (como STOP).
void entrarModoNormal() {
  if (modo == MODO_PASSO || modo == MODO_AUTO) pararExecucao(PARADA_STOP);
  desligarSaidas(true);          // apaga bombas, preventivos, display e buzzer da CPU
  noTone(BUZZER);
  buzzerTocando = false;
  somManutAgora = false;
  apagarPainel();
  modoNormal = true;
  modoManutencao = false;
  for (uint8_t i = 0; i < 3; i++) {
    leituraAceita[i] = -1000;    // primeira leitura nova é sempre aceita
  }
  escreverCabecalhoPainel();
  Serial.println(F("  MODO NORMAL: painel em tempo real. O programa da CPU continua na memoria."));
  Serial.println(F("  Digite MANUTENCAO para pausar o tempo real e controlar o painel."));
}

// Entra na CPU do trabalho: apaga o painel para os pinos ficarem livres.
void entrarModoCpu() {
  apagarPainel();
  noTone(BUZZER);
  buzzerTocando = false;
  somManutAgora = false;
  modoNormal = false;
  modoManutencao = false;
  desligarSaidas(false);         // escreve o estado da CPU nos pinos (tudo apagado)
  if (USAR_LCD) lcd.clear();
  Serial.println(F("  MODO CPU (trabalho). Digite NORMAL para voltar ao painel."));
}

// Apaga todos os LEDs das colunas e os avisos.
void apagarPainel() {
  for (uint8_t i = 0; i < LEDS_POR_COLUNA; i++) {
    digitalWrite(LEDS_COLUNA_1[i], LOW);
    digitalWrite(LEDS_COLUNA_2[i], LOW);
    digitalWrite(LEDS_COLUNA_3[i], LOW);
  }
  for (uint8_t i = 0; i < 3; i++) digitalWrite(AVISOS[i], LOW);
  piscaAceso = false;
}

// ZONA MORTA: só aceita a leitura nova se ela mudou de verdade.
// O tremor do ruído (1 ou 2 números) não passa; girar o potenciômetro passa.
int segurarLeitura(int leituraNova, int leituraAnterior) {
  leituraNova = constrain(leituraNova, LEITURA_VAZIO, LEITURA_CHEIO);
  if (leituraNova == LEITURA_CHEIO || leituraNova == LEITURA_VAZIO) return leituraNova;  // pontas: sempre
  if (abs(leituraNova - leituraAnterior) > ZONA_MORTA) return leituraNova;              // mudou de verdade
  return leituraAnterior;                                                               // só tremeu
}

// Acende os primeiros LEDs da coluna e apaga o resto (de baixo para cima).
// Cada LED vale 1/6 da fileira; o último vermelho só acende com 100%.
void mostrarNaColuna(const int pinos[], int porcentagem) {
  int quantosAcesos = map(porcentagem, 0, 100, 0, LEDS_POR_COLUNA);
  for (uint8_t i = 0; i < LEDS_POR_COLUNA; i++) {
    digitalWrite(pinos[i], (i < quantosAcesos) ? HIGH : LOW);
  }
}

void escreverCabecalhoPainel() {
  if (!USAR_LCD) return;
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(" F1    F2    F3 ");
}

// Reinicia a LCD (contra ruído) e redesenha o que cada modo mostra.
void reiniciarLcd() {
  lcd.begin(16, 2);                          // também limpa a tela
  if (modoNormal)          escreverCabecalhoPainel();   // a linha de baixo volta em até 200 ms
  else if (modoManutencao) lcdManutPendente = true;
  // modo CPU: atualizarLcd() reescreve as duas linhas a cada 200 ms
}

// Teste de montagem: enche cada coluna, acende os 3 avisos e dá um bip.
void testeDeMontagem() {
  if (USAR_LCD) {
    lcd.setCursor(0, 1);
    lcd.print("Testando LEDs...");
  }
  testarColuna(LEDS_COLUNA_1);
  testarColuna(LEDS_COLUNA_2);
  testarColuna(LEDS_COLUNA_3);
  digitalWrite(AVISO_CHEIA_1, HIGH);
  delay(200);
  digitalWrite(AVISO_CHEIA_2, HIGH);
  delay(200);
  digitalWrite(AVISO_CHEIA_3, HIGH);
  tone(BUZZER, SOM_DO_BUZZER, 200);   // bip de 0,2 s (o 3º número é a duração)
  delay(400);
  digitalWrite(AVISO_CHEIA_1, LOW);
  digitalWrite(AVISO_CHEIA_2, LOW);
  digitalWrite(AVISO_CHEIA_3, LOW);
}

void testarColuna(const int pinos[]) {
  for (uint8_t i = 0; i < LEDS_POR_COLUNA; i++) {
    digitalWrite(pinos[i], HIGH);
    delay(100);
  }
  delay(300);
  for (uint8_t i = 0; i < LEDS_POR_COLUNA; i++) digitalWrite(pinos[i], LOW);
}


// =====================================================================
// 11. SAÍDAS DA CPU: bombas, preventivos, corretivos e buzzer
// =====================================================================
// Copia o estado guardado nas variáveis para os pinos de verdade.
// Cada bomba usa a SUA coluna de LEDs (ver seção 1):
//   verdes = bomba ligada, amarelos = preventivo, vermelhos + aviso = corretivo.
// O dígito da faixa (INFO) aparece na LCD (atualizarLcd).
void atualizarSaidas() {
  for (uint8_t i = 0; i < 3; i++) {
    const int* coluna = COLUNAS[i];
    uint8_t bomba      = bombaLigada[i]     ? HIGH : LOW;
    uint8_t preventivo = preventivoAtivo[i] ? HIGH : LOW;
    uint8_t corretivo  = corretivoAtivo[i]  ? HIGH : LOW;
    digitalWrite(coluna[POS_BOMBA],          bomba);
    digitalWrite(coluna[POS_BOMBA + 1],      bomba);
    digitalWrite(coluna[POS_PREVENTIVO],     preventivo);
    digitalWrite(coluna[POS_PREVENTIVO + 1], preventivo);
    digitalWrite(coluna[POS_CORRETIVO],      corretivo);
    digitalWrite(coluna[POS_CORRETIVO + 1],  corretivo);
    digitalWrite(AVISOS[i],                  corretivo);
  }

  // O buzzer fica ligado enquanto QUALQUER corretiva estiver ativa.
  bool deveTocar = algumCorretivoAtivo();
  if (deveTocar != buzzerTocando) {          // só mexe se mudou
    buzzerTocando = deveTocar;
    if (deveTocar) tone(BUZZER, SOM_DO_BUZZER);
    else           noTone(BUZZER);
  }
}

bool algumCorretivoAtivo() {
  return corretivoAtivo[0] || corretivoAtivo[1] || corretivoAtivo[2];
}

void desligarSaidas(bool apagarDisplay) {
  for (uint8_t i = 0; i < 3; i++) {
    bombaLigada[i] = false;
    preventivoAtivo[i] = false;
    corretivoAtivo[i] = false;
  }
  if (apagarDisplay) digitoDisplay = 0;
  atualizarSaidas();
}

// LCD EXTRA: mostra o estado da CPU (não muda nada, só lê as variáveis).
//   +----------------+
//   |PC=0x05 ACC=-10 |   <- ou CARGA / PRONTO / PARADO
//   | 45  20 ---  D5 |   <- nível das bombas 1, 2, 3 e o DISPLAY da faixa (D5)
//   +----------------+
// Cada linha é montada com 16 caracteres certinhos: o texto novo cobre o
// antigo, sem precisar de lcd.clear() (que faz a tela piscar).
void atualizarLcd() {
  char linha0[17];
  char linha1[17];

  if (modo == MODO_CARGA) {
    snprintf(linha0, sizeof(linha0), "CARGA prox 0x%02X", ponteiroCarga);
  } else if (modo == MODO_SEM_PROGRAMA) {
    snprintf(linha0, sizeof(linha0), "Digite LOAD");
  } else if (modo == MODO_PRONTO) {
    snprintf(linha0, sizeof(linha0), "PRONTO RUN/AUTO");
  } else if (modo == MODO_PARADO) {
    const char* motivo = "ERRO";
    if (motivoParada == PARADA_HALT) motivo = "HALT";
    if (motivoParada == PARADA_STOP) motivo = "STOP";
    snprintf(linha0, sizeof(linha0), "PARADO: %s", motivo);
  } else {
    snprintf(linha0, sizeof(linha0), "PC=0x%02X ACC=%+d", PC, ACC);
  }

  char nivelTexto[3][4];
  for (uint8_t i = 0; i < 3; i++) {
    if (nivelValido[i]) snprintf(nivelTexto[i], sizeof(nivelTexto[i]), "%3d", NIVEL[i]);
    else                snprintf(nivelTexto[i], sizeof(nivelTexto[i]), "---");
  }
  char digito = (digitoDisplay == 0) ? '-' : (char)('0' + digitoDisplay);
  snprintf(linha1, sizeof(linha1), "%s %s %s  D%c", nivelTexto[0], nivelTexto[1], nivelTexto[2], digito);

  // Completa com espaços até 16 caracteres
  for (uint8_t n = strlen(linha0); n < 16; n++) linha0[n] = ' ';
  for (uint8_t n = strlen(linha1); n < 16; n++) linha1[n] = ' ';
  linha0[16] = '\0';
  linha1[16] = '\0';

  lcd.setCursor(0, 0);
  lcd.print(linha0);
  lcd.setCursor(0, 1);
  lcd.print(linha1);
}

// Faixas do enunciado. A do 8 é mais larga (71 a 90%) de propósito.
uint8_t digitoDaFaixa(uint8_t percentual) {
  if (percentual <= 10) return 1;
  if (percentual <= 20) return 2;
  if (percentual <= 30) return 3;
  if (percentual <= 40) return 4;
  if (percentual <= 50) return 5;
  if (percentual <= 60) return 6;
  if (percentual <= 70) return 7;
  if (percentual <= 90) return 8;
  return 9;
}

// =====================================================================
// 12. ERROS E IMPRESSÃO NO MONITOR SERIAL
// =====================================================================
// Erro na carga ou num comando: a linha é recusada e nada muda.
void erroMontagem() {
  Serial.print(F("  ERRO (linha rejeitada, memoria nao alterada): "));
}

// Erro na execução: para tudo, desliga as saídas e diz onde foi.
void erroExecucao() {
  desligarSaidas(false);
  pararExecucao(PARADA_ERRO);
  Serial.print(F("  ERRO DE EXECUCAO em "));
  imprimirHex2(enderecoEmExecucao);
  Serial.print(F(" (execucao interrompida, saidas desligadas): "));
}

// Endereço sempre com 0x e 2 dígitos: 0x05, 0x7F.
void imprimirHex2(uint8_t valor) {
  const char* HEXA = "0123456789ABCDEF";
  Serial.print(F("0x"));
  Serial.print(HEXA[valor >> 4]);     // dígito da esquerda
  Serial.print(HEXA[valor & 0x0F]);   // dígito da direita
}

// Escreve os bits do mais alto para o mais baixo, sem cortar zeros.
void imprimirBinario(uint16_t valor, uint8_t bits) {
  for (int b = bits - 1; b >= 0; b--) {
    Serial.print(((valor >> b) & 1) ? '1' : '0');
  }
}

// Mostra a palavra separada por campos: OP=1001 X=01 R=00 VALOR=00011110
void imprimirCampos(uint16_t palavra) {
  Serial.print(F("[OP="));
  imprimirBinario(palavra >> 12, 4);
  Serial.print(F(" X="));
  imprimirBinario(palavra >> 10, 2);
  Serial.print(F(" R="));
  imprimirBinario(palavra >> 8, 2);
  Serial.print(F(" VALOR="));
  imprimirBinario(palavra, 8);
  Serial.print(F("] "));
  imprimirInstrucao((palavra >> 12) & 0x0F, (palavra >> 10) & 0x03, palavra & 0xFF);
}

// Reconstrói o texto da instrução a partir dos CAMPOS decodificados.
void imprimirInstrucao(uint8_t opcode, uint8_t bomba, uint8_t valor) {
  Serial.print(MNEMONICO[opcode]);
  switch (formatoDoOpcode(opcode)) {
    case FMT_BOMBA:
      Serial.print(' ');
      Serial.print(bomba);
      break;
    case FMT_CMP:
      Serial.print(' ');
      Serial.print(bomba);
      Serial.print(F(", "));
      Serial.print(valor);
      break;
    case FMT_ENDERECO:
      Serial.print(' ');
      imprimirHex2(valor);
      break;
    case FMT_TEMPO:
      Serial.print(' ');
      Serial.print(valor);
      break;
  }
}

// ACC com sinal e os 8 bits em complemento de 2. Ex.: -10 = 11110110.
void imprimirAcc() {
  Serial.print(F("ACC="));
  if (ACC >= 0) Serial.print('+');
  Serial.print(ACC);
  Serial.print(F(" ("));
  imprimirBinario((uint8_t)ACC, 8);
  Serial.print(')');
}

void imprimirComparacao() {
  if (!comparacaoValida) {
    Serial.print(F("FLAGS: sem comparacao valida"));
    return;
  }
  Serial.print(F("FLAGS: L="));
  Serial.print(FLAG_L ? 1 : 0);
  Serial.print(F(" Z="));
  Serial.print(FLAG_Z ? 1 : 0);
  Serial.print(F(" G="));
  Serial.print(FLAG_G ? 1 : 0);
}

void imprimirNiveis() {
  Serial.print(F("NIVEL:"));
  for (uint8_t i = 0; i < 3; i++) {
    Serial.print(F(" B"));
    Serial.print(i + 1);
    Serial.print('=');
    if (nivelValido[i]) {
      Serial.print(NIVEL[i]);
      Serial.print('%');
    } else {
      Serial.print(F("---"));
    }
  }
}

void imprimirSaidas() {
  Serial.print(F("SAIDAS: bombas="));
  for (uint8_t i = 0; i < 3; i++) Serial.print(bombaLigada[i] ? '1' : '0');
  Serial.print(F(" preventivo="));
  for (uint8_t i = 0; i < 3; i++) Serial.print(preventivoAtivo[i] ? '1' : '0');
  Serial.print(F(" corretivo="));
  for (uint8_t i = 0; i < 3; i++) Serial.print(corretivoAtivo[i] ? '1' : '0');
  Serial.print(F(" buzzer="));
  Serial.print(buzzerTocando ? 1 : 0);
  Serial.print(F(" display="));
  if (digitoDisplay == 0) Serial.print(F("apagado"));
  else                    Serial.print(digitoDisplay);
}

// O que aparece depois de cada instrução executada (exigência do enunciado):
// endereço executado, IR em binário, instrução decodificada, ACC com sinal,
// flags, níveis, saídas e o próximo PC (ou o estado de parada).
//   [0x02] IR=1001010000011110  CMP 1, 30
//          ACC=-10 (11110110)  FLAGS: L=1 Z=0 G=0
//          NIVEL: B1=20% B2=--- B3=---
//          SAIDAS: bombas=000 preventivo=000 corretivo=000 buzzer=0 display=apagado
//          PROXIMO PC=0x03
void mostrarRastro(uint8_t endereco, uint8_t opcode, uint8_t bomba, uint8_t valor) {
  Serial.print(F("  ["));
  imprimirHex2(endereco);
  Serial.print(F("] IR="));
  imprimirBinario(IR, BITS_PALAVRA);
  Serial.print(F("  "));
  imprimirInstrucao(opcode, bomba, valor);   // texto refeito a partir dos CAMPOS do IR
  Serial.println();

  Serial.print(F("         "));
  imprimirAcc();
  Serial.print(F("  "));
  imprimirComparacao();
  Serial.println();

  Serial.print(F("         "));
  imprimirNiveis();
  Serial.println();

  Serial.print(F("         "));
  imprimirSaidas();
  Serial.println();

  Serial.print(F("         "));
  if (modo == MODO_PARADO) {
    Serial.print(F("PROXIMO: parado ("));
    if (motivoParada == PARADA_HALT) Serial.print(F("HALT"));
    if (motivoParada == PARADA_STOP) Serial.print(F("STOP"));
    if (motivoParada == PARADA_ERRO) Serial.print(F("ERRO"));
    Serial.print(')');
  } else {
    Serial.print(F("PROXIMO PC="));
    imprimirHex2(PC);
    if (esperando) {
      Serial.print(F("  (WAIT de "));
      Serial.print(duracaoEspera);
      Serial.print(F(" ms em andamento)"));
    }
  }
  Serial.println();
}


// =====================================================================
// 13. MODO MANUTENÇÃO: o tempo real para e o painel obedece a você
// =====================================================================
// Caminho de cada linha digitada (o mesmo da CPU, só que imediato):
//   texto "SET 2, 50"
//     -> MONTAGEM: valida e codifica em 16 bits  0001 10 00 00110010
//     -> DECODIFICAÇÃO: separa os campos com >> e & (executarManutencao)
//     -> EXECUÇÃO: muda o estado do painel (ledsManut, avisoManut...)
//     -> SAÍDA: aplicarPainelManutencao() copia o estado para os pinos
// Nada é gravado na MEM_PROG: o programa da CPU continua intacto.

// Palavras que entram no modo manutenção (sem acento, já em maiúsculas).
bool ehComandoManutencao(const char* palavra) {
  return strcmp(palavra, "MANUTENCAO") == 0 || strcmp(palavra, "MANUT") == 0 ||
         strcmp(palavra, "CONSERTO") == 0   || strcmp(palavra, "REVISAO") == 0;
}

void entrarModoManutencao() {
  if (modoManutencao) {
    Serial.println(F("  Ja esta no MODO MANUTENCAO. AJUDA lista as instrucoes; SAIR volta ao tempo real."));
    return;
  }
  bool vinhaDoTempoReal = modoNormal;

  // Se a CPU estava executando, ela para (como STOP). O programa fica na memória.
  if (modo == MODO_PASSO || modo == MODO_AUTO) pararExecucao(PARADA_STOP);
  desligarSaidas(true);          // estado da CPU: tudo desligado
  noTone(BUZZER);
  buzzerTocando = false;
  apagarPainel();

  modoNormal = false;            // para de ler os potenciômetros e de escrever no Serial
  modoManutencao = true;
  limparEstadoManutencao();

  // Vindo do tempo real, o painel "congela" do jeito que estava.
  if (vinhaDoTempoReal) {
    for (uint8_t i = 0; i < 3; i++) {
      if (ultimaFileira[i] >= 0) definirNivelManut(i, (uint8_t)ultimaFileira[i]);
    }
  }
  aplicarPainelManutencao();
  if (USAR_LCD) lcd.clear();
  lcdManutPendente = true;

  Serial.println();
  Serial.println(F("  ================= MODO MANUTENCAO ================="));
  Serial.println(F("  Tempo real PAUSADO: os potenciometros nao mexem mais no painel"));
  Serial.println(F("  e o Serial so responde ao que voce digitar."));
  if (vinhaDoTempoReal) Serial.println(F("  O painel ficou congelado como estava. Agora quem manda e voce."));
  Serial.println(F("  Cada instrucao vira uma palavra de 16 bits e e executada na hora."));
  Serial.println(F("  Ex.: SET 2, 50 | LED 1, 4 | AVISO 3 | BEEP 5 | ALARME | CLRALL"));
  Serial.println(F("  AJUDA = lista completa | ESTADO = como esta o painel | SAIR = volta ao tempo real"));
  mostrarEstadoManutencao();
}

// Roda a cada volta do loop() no modo manutenção. Não lê potenciômetro
// nem escreve no Serial: só cuida do que depende do tempo (fim do BEEP,
// pisca do ALARME) e da LCD. Sem delay(): o Serial segue sendo atendido.
void rodarModoManutencao() {
  if (beepAtivo && millis() - inicioBeep >= duracaoBeep) {
    beepAtivo = false;
    aplicarPainelManutencao();
  }
  if (millis() - ultimaVoltaManut < ATUALIZAR_PAINEL_A_CADA) return;
  ultimaVoltaManut = millis();

  if (alarmeManut) {                 // mesmo ritmo do modo normal: 200 ms aceso, 200 ms apagado
    piscaAceso = !piscaAceso;
    aplicarPainelManutencao();
  }
  if (USAR_LCD && lcdManutPendente) {
    lcdManutPendente = false;
    escreverLcdManutencao();
  }
}

void ajudaManutencao() {
  Serial.println(F("  INSTRUCOES DE MANUTENCAO  (c = coluna 1 a 3 | l = LED 1 a 6, de baixo para cima"));
  Serial.println(F("                             n = 0 a 100 | t = 1 a 255, em unidades de 100 ms)"));
  Serial.println(F("    SET c, n     coluna c mostra n% (mesma regra do tempo real; 100% acende o aviso)"));
  Serial.println(F("    LED c, l     acende o LED l da coluna c     LEDOFF c, l  apaga o LED l da coluna c"));
  Serial.println(F("    FILL c       acende a coluna inteira        CLR c        apaga a coluna e o aviso dela"));
  Serial.println(F("    AVISO c      acende o aviso 'cheia' de c    AVISOFF c    apaga o aviso de c"));
  Serial.println(F("    BUZON        buzzer ligado direto           BUZOFF       silencia (buzzer, bipe e alarme)"));
  Serial.println(F("    BEEP t       bipe de t x 100 ms             ALARME       simula as 3 cheias (pisca + apita)"));
  Serial.println(F("    READ c       le o potenciometro da coluna c uma vez (o painel nao muda)"));
  Serial.println(F("    ALL          acende os 21 LEDs              CLRALL       apaga tudo e silencia"));
  Serial.println(F("    TESTE        teste de montagem (enche as colunas, acende os avisos, bip)"));
  Serial.println(F("  ESTADO mostra o painel | SAIR (ou NORMAL) volta ao tempo real | LOAD, RUN... vao para o modo CPU"));
  Serial.println(F("  A virgula e opcional: SET 2, 50 e SET 2 50 valem igual. ';' comeca comentario."));
}

// ---- MONTADOR DA MANUTENÇÃO: texto -> palavra de 16 bits ----
void montarEExecutarManutencao(const char* mnemonico, char* operandos) {
  int opcode = opcodeManutencao(mnemonico);
  if (opcode <= 0) {
    erroManutencao();
    Serial.print(F("instrucao de manutencao desconhecida: '"));
    Serial.print(mnemonico);
    Serial.println(F("'. Digite AJUDA."));
    return;
  }

  char token1[8];
  char token2[8];
  char* p = operandos;
  uint8_t coluna = 0;
  uint8_t valor  = 0;
  uint8_t formato = formatoManutencao(opcode);

  switch (formato) {
    case MFMT_COL_NIVEL:                               // SET c, n
    case MFMT_COL_LED: {                               // LED c, l  /  LEDOFF c, l
      bool temDois = pegarToken(p, token1, sizeof(token1));
      pularEspacos(p);
      if (*p == ',') p++;                              // vírgula opcional
      temDois = temDois && pegarToken(p, token2, sizeof(token2));
      if (!temDois) {
        erroManutencao();
        Serial.print(mnemonico);
        if (formato == MFMT_COL_NIVEL) Serial.println(F(" precisa de 2 operandos: SET c, n (coluna 1 a 3, n de 0 a 100)."));
        else                           Serial.println(F(" precisa de 2 operandos: coluna (1 a 3) e LED (1 a 6). Ex.: LED 1, 4"));
        return;
      }
      if (!fimDosOperandos(p)) {
        erroManutencao();
        Serial.println(F("excesso de operandos."));
        return;
      }
      if (!lerNumeroManut(token1, 1, 3, F("coluna"), coluna)) return;
      if (formato == MFMT_COL_NIVEL) {
        if (!lerNumeroManut(token2, 0, 100, F("percentual n"), valor)) return;
      } else {
        if (!lerNumeroManut(token2, 1, LEDS_POR_COLUNA, F("LED"), valor)) return;
      }
      break;
    }

    case MFMT_COLUNA:                                  // FILL 1, AVISO 3, READ 2...
      if (!pegarToken(p, token1, sizeof(token1))) {
        erroManutencao();
        Serial.print(mnemonico);
        Serial.println(F(" precisa de 1 operando: a coluna (1, 2 ou 3)."));
        return;
      }
      if (!fimDosOperandos(p)) {
        erroManutencao();
        Serial.println(F("excesso de operandos."));
        return;
      }
      if (!lerNumeroManut(token1, 1, 3, F("coluna"), coluna)) return;
      break;

    case MFMT_TEMPO:                                   // BEEP t
      if (!pegarToken(p, token1, sizeof(token1))) {
        erroManutencao();
        Serial.println(F("BEEP precisa de 1 operando: t (1 a 255, em unidades de 100 ms)."));
        return;
      }
      if (!fimDosOperandos(p)) {
        erroManutencao();
        Serial.println(F("excesso de operandos."));
        return;
      }
      if (!lerNumeroManut(token1, 1, TEMPO_MAXIMO_WAIT, F("tempo t"), valor)) return;
      break;

    case MFMT_SEM_OPERANDO:                            // BUZON, ALARME, CLRALL...
      if (!fimDosOperandos(p)) {
        erroManutencao();
        Serial.print(mnemonico);
        Serial.println(F(" nao recebe operandos."));
        return;
      }
      break;
  }

  // Mesma função codificar() da CPU: opcode << 12 | coluna << 10 | valor
  uint16_t palavra = codificar(opcode, coluna, valor);
  Serial.print(F("  MANUT | "));
  imprimirBinario(palavra, BITS_PALAVRA);
  Serial.print(F("   "));
  imprimirCamposManut(palavra);
  Serial.println();

  executarManutencao(palavra);   // daqui para frente só a palavra importa
}

int opcodeManutencao(const char* texto) {
  for (uint8_t op = 1; op < 16; op++) {
    if (strcmp(texto, MNEMONICO_MANUT[op]) == 0) return op;
  }
  return -1;
}

uint8_t formatoManutencao(uint8_t opcode) {
  if (opcode == MOP_SET)                                  return MFMT_COL_NIVEL;
  if (opcode == MOP_LED || opcode == MOP_LEDOFF)          return MFMT_COL_LED;
  if ((opcode >= MOP_FILL && opcode <= MOP_AVISOFF) || opcode == MOP_READ) return MFMT_COLUNA;
  if (opcode == MOP_BEEP)                                 return MFMT_TEMPO;
  if (opcode == MOP_BUZON || opcode == MOP_BUZOFF || opcode == MOP_ALARME ||
      opcode == MOP_ALL   || opcode == MOP_CLRALL || opcode == MOP_TESTE)  return MFMT_SEM_OPERANDO;
  return MFMT_INVALIDO;
}

// Inteiro sem sinal entre minimo e maximo. Se não for, explica o erro.
bool lerNumeroManut(const char* token, int minimo, int maximo, const __FlashStringHelper* nome, uint8_t& valor) {
  if (!soDigitos(token) || strlen(token) > 3 || atoi(token) < minimo || atoi(token) > maximo) {
    erroManutencao();
    Serial.print(F("valor invalido para "));
    Serial.print(nome);
    Serial.print(F(": '"));
    Serial.print(token);
    Serial.print(F("' (use "));
    Serial.print(minimo);
    Serial.print(F(" a "));
    Serial.print(maximo);
    Serial.println(F(")."));
    return false;
  }
  valor = (uint8_t)atoi(token);
  return true;
}

// Confere se os campos combinam com o formato do opcode (igual à UC da CPU).
bool palavraManutValida(uint8_t opcode, uint8_t coluna, uint8_t reservado, uint8_t valor) {
  if (reservado != 0) return false;
  switch (formatoManutencao(opcode)) {
    case MFMT_COL_NIVEL:    return coluna != 0 && valor <= 100;
    case MFMT_COL_LED:      return coluna != 0 && valor >= 1 && valor <= LEDS_POR_COLUNA;
    case MFMT_COLUNA:       return coluna != 0 && valor == 0;
    case MFMT_TEMPO:        return coluna == 0 && valor >= 1;
    case MFMT_SEM_OPERANDO: return coluna == 0 && valor == 0;
  }
  return false;   // opcode 0000
}

// ---- DECODIFICAÇÃO E EXECUÇÃO DA PALAVRA DE MANUTENÇÃO ----
void executarManutencao(uint16_t palavra) {
  uint8_t opcode    = (palavra >> 12) & 0x0F;   // bits 15..12
  uint8_t coluna    = (palavra >> 10) & 0x03;   // bits 11..10
  uint8_t reservado = (palavra >> 8)  & 0x03;   // bits 9..8 (devem ser 00)
  uint8_t valor     =  palavra        & 0xFF;   // bits 7..0

  if (!palavraManutValida(opcode, coluna, reservado, valor)) {
    erroManutencao();
    Serial.print(F("palavra invalida "));
    imprimirBinario(palavra, BITS_PALAVRA);
    Serial.println(F("."));
    return;
  }

  uint8_t i = coluna - 1;                       // coluna 1 -> posição 0 (só vale se coluna != 0)
  Serial.print(F("  -> "));

  switch (opcode) {
    case MOP_SET:
      definirNivelManut(i, valor);
      Serial.print(F("coluna "));
      Serial.print(coluna);
      Serial.print(F(" em "));
      Serial.print(valor);
      Serial.print(F("%: "));
      Serial.print(quantosBits(ledsManut[i]));
      Serial.print(F(" de 6 LEDs acesos"));
      if (valor == 100) Serial.print(F(", aviso aceso"));
      if (alarmeManut)  Serial.print(F(" | as 3 em 100%: ALARME (avisos piscam + buzzer)"));
      Serial.println();
      break;

    case MOP_LED:
    case MOP_LEDOFF: {
      uint8_t bit = valor - 1;                  // LED 1 -> bit 0
      if (opcode == MOP_LED) ledsManut[i] |=  (uint8_t)(1 << bit);   // OU liga o bit
      else                   ledsManut[i] &= (uint8_t)~(1 << bit);   // E com a máscara invertida desliga
      nivelManut[i] = -1;                       // a coluna passa a ser "manual"
      Serial.print(F("LED "));
      Serial.print(valor);
      Serial.print(F(" da coluna "));
      Serial.print(coluna);
      Serial.print(F(" (pino "));
      Serial.print(COLUNAS[i][bit]);
      Serial.print(F(", "));
      if (bit < 2)      Serial.print(F("verde"));
      else if (bit < 4) Serial.print(F("amarelo"));
      else              Serial.print(F("vermelho"));
      Serial.println(opcode == MOP_LED ? F(") aceso") : F(") apagado"));
      break;
    }

    case MOP_FILL:
      ledsManut[i] = 0x3F;                      // 111111: os 6 LEDs
      nivelManut[i] = -1;
      Serial.print(F("coluna "));
      Serial.print(coluna);
      Serial.println(F(" inteira acesa"));
      break;

    case MOP_CLR:
      ledsManut[i] = 0;
      avisoManut[i] = false;
      nivelManut[i] = -1;
      Serial.print(F("coluna "));
      Serial.print(coluna);
      Serial.println(F(" e o aviso dela apagados"));
      break;

    case MOP_AVISO:
    case MOP_AVISOFF:
      avisoManut[i] = (opcode == MOP_AVISO);
      Serial.print(F("aviso 'cheia' "));
      Serial.print(coluna);
      Serial.print(F(" (pino "));
      Serial.print(AVISOS[i]);
      Serial.println(avisoManut[i] ? F(") aceso") : F(") apagado"));
      if (alarmeManut) Serial.println(F("     (o ALARME esta piscando os avisos: BUZOFF para parar o pisca)"));
      break;

    case MOP_BUZON:
      buzzerManut = true;
      Serial.print(F("buzzer (pino "));
      Serial.print(BUZZER);
      Serial.println(F(") ligado direto. BUZOFF desliga."));
      break;

    case MOP_BUZOFF:
      buzzerManut = false;
      beepAtivo = false;
      alarmeManut = false;
      piscaAceso = false;
      Serial.println(F("buzzer silenciado (BUZON, BEEP e ALARME desligados)"));
      break;

    case MOP_BEEP:
      beepAtivo = true;
      inicioBeep = millis();
      duracaoBeep = (unsigned long)valor * 100;
      Serial.print(F("bipe de "));
      Serial.print(duracaoBeep);
      Serial.println(F(" ms (o Serial continua respondendo)"));
      break;

    case MOP_ALARME:
      alarmeManut = true;
      Serial.println(F("ALARME das 3 fileiras cheias: avisos piscando e buzzer apitando. BUZOFF para."));
      break;

    case MOP_READ: {
      int leitura = lerPotenciometro(POTENCIOMETROS[i]);
      Serial.print(F("A"));
      Serial.print(i);
      Serial.print(F(" = "));
      Serial.print(leitura);
      Serial.print(F(" de 1023 -> "));
      Serial.print(calcularPorcentagem(leitura));
      Serial.print(F("% (so leitura: o painel nao muda. Para mostrar, use SET "));
      Serial.print(coluna);
      Serial.print(F(", "));
      Serial.print(calcularPorcentagem(leitura));
      Serial.println(F(")"));
      break;
    }

    case MOP_ALL:
      for (uint8_t c = 0; c < 3; c++) {
        ledsManut[c] = 0x3F;
        avisoManut[c] = true;
        nivelManut[c] = -1;
      }
      Serial.println(F("os 21 LEDs acesos (18 das colunas + 3 avisos)"));
      break;

    case MOP_CLRALL:
      limparEstadoManutencao();
      Serial.println(F("painel todo apagado e buzzer silenciado"));
      break;

    case MOP_TESTE:
      Serial.println(F("teste de montagem: enchendo as colunas, avisos e bip (uns 3 s)..."));
      apagarPainel();
      noTone(BUZZER);
      somManutAgora = false;
      testeDeMontagem();          // o mesmo teste do início (usa delay, mas é curto)
      Serial.println(F("     teste concluido: o painel volta como estava"));
      break;
  }

  aplicarPainelManutencao();
  lcdManutPendente = true;
  imprimirPainelManut();
}

// SET: a coluna mostra n% com a MESMA regra do tempo real (map de 0..100
// para 0..6 LEDs) e o aviso acende em 100%. Se as 3 ficarem em 100%,
// liga o alarme, como o painel de verdade faria.
void definirNivelManut(uint8_t i, uint8_t porcentagem) {
  nivelManut[i] = porcentagem;
  ledsManut[i]  = mascaraDaPorcentagem(porcentagem);
  avisoManut[i] = (porcentagem == 100);
  alarmeManut   = (nivelManut[0] == 100 && nivelManut[1] == 100 && nivelManut[2] == 100);
  if (!alarmeManut) piscaAceso = false;
}

// Ex.: 50% -> map dá 3 LEDs -> (1 << 3) - 1 = 0b000111 (LEDs 1, 2 e 3)
uint8_t mascaraDaPorcentagem(int porcentagem) {
  int quantos = map(constrain(porcentagem, 0, 100), 0, 100, 0, LEDS_POR_COLUNA);
  return (uint8_t)((1 << quantos) - 1);
}

uint8_t quantosBits(uint8_t mascara) {
  uint8_t n = 0;
  for (uint8_t b = 0; b < 8; b++) n += (mascara >> b) & 1;
  return n;
}

void limparEstadoManutencao() {
  for (uint8_t i = 0; i < 3; i++) {
    ledsManut[i] = 0;
    avisoManut[i] = false;
    nivelManut[i] = -1;
  }
  buzzerManut = false;
  alarmeManut = false;
  beepAtivo = false;
  piscaAceso = false;
}

// Copia o estado da manutenção para os pinos (LEDs, avisos e buzzer).
void aplicarPainelManutencao() {
  for (uint8_t c = 0; c < 3; c++) {
    for (uint8_t b = 0; b < LEDS_POR_COLUNA; b++) {
      digitalWrite(COLUNAS[c][b], ((ledsManut[c] >> b) & 1) ? HIGH : LOW);
    }
    bool aviso = alarmeManut ? piscaAceso : avisoManut[c];   // no alarme, os 3 piscam juntos
    digitalWrite(AVISOS[c], aviso ? HIGH : LOW);
  }

  bool som = buzzerManut || beepAtivo || (alarmeManut && piscaAceso);
  if (som != somManutAgora) {                // só mexe no buzzer se mudou
    somManutAgora = som;
    if (som) tone(BUZZER, SOM_DO_BUZZER);
    else     noTone(BUZZER);
  }
}

// LCD na manutenção:
//   +----------------+        +----------------+
//   |MODO MANUTENCAO |   ou   |MANUTENCAO  ALRM|   (alarme ligado)
//   | 50%  MAN  100% |        |100%  100%  100%|
//   +----------------+        +----------------+
// MAN = coluna montada à mão (LED, FILL, CLR...), sem porcentagem.
void escreverLcdManutencao() {
  char linha0[17];
  char linha1[17];
  strcpy(linha0, alarmeManut ? "MANUTENCAO  ALRM" : "MODO MANUTENCAO ");
  char pedaco[3][5];
  for (uint8_t i = 0; i < 3; i++) {
    if (nivelManut[i] >= 0) snprintf(pedaco[i], sizeof(pedaco[i]), "%3d%%", nivelManut[i]);
    else                    snprintf(pedaco[i], sizeof(pedaco[i]), "MAN ");
  }
  snprintf(linha1, sizeof(linha1), "%s  %s  %s", pedaco[0], pedaco[1], pedaco[2]);
  lcd.setCursor(0, 0);
  lcd.print(linha0);
  lcd.setCursor(0, 1);
  lcd.print(linha1);
}

void mostrarEstadoManutencao() {
  Serial.println(F("  ---- ESTADO DO PAINEL (MANUTENCAO) ----"));
  Serial.println(F("  LEDs da esquerda para a direita = LED 1 (verde de baixo) ate LED 6 (vermelho de cima)"));
  for (uint8_t c = 0; c < 3; c++) {
    Serial.print(F("  Coluna "));
    Serial.print(c + 1);
    Serial.print(F(" (pinos "));
    Serial.print(COLUNAS[c][0]);
    Serial.print('-');
    Serial.print(COLUNAS[c][LEDS_POR_COLUNA - 1]);
    Serial.print(F("): "));
    imprimirLedsColuna(ledsManut[c]);
    Serial.print(F("  "));
    Serial.print(quantosBits(ledsManut[c]));
    Serial.print(F(" de 6  "));
    if (nivelManut[c] >= 0) {
      Serial.print(F("nivel="));
      Serial.print(nivelManut[c]);
      Serial.print('%');
    } else {
      Serial.print(F("manual"));
    }
    Serial.print(F("  aviso(pino "));
    Serial.print(AVISOS[c]);
    Serial.print(F(")="));
    Serial.println(avisoManut[c] ? 1 : 0);
  }
  Serial.print(F("  Buzzer (pino "));
  Serial.print(BUZZER);
  Serial.print(F("): BUZON="));
  Serial.print(buzzerManut ? 1 : 0);
  Serial.print(F(" BEEP="));
  Serial.print(beepAtivo ? 1 : 0);
  Serial.print(F(" ALARME="));
  Serial.println(alarmeManut ? 1 : 0);
}

// Linha curta depois de cada instrução:
//   PAINEL: C1=111000 C2=000000 C3=111111 | avisos=001 | buzzer=0 | alarme=0
void imprimirPainelManut() {
  Serial.print(F("     PAINEL:"));
  for (uint8_t c = 0; c < 3; c++) {
    Serial.print(F(" C"));
    Serial.print(c + 1);
    Serial.print('=');
    imprimirLedsColuna(ledsManut[c]);
  }
  Serial.print(F(" | avisos="));
  for (uint8_t c = 0; c < 3; c++) Serial.print(avisoManut[c] ? '1' : '0');
  Serial.print(F(" | buzzer="));
  Serial.print((buzzerManut || beepAtivo) ? 1 : 0);
  Serial.print(F(" | alarme="));
  Serial.println(alarmeManut ? 1 : 0);
}

// LED 1 primeiro (esquerda) até LED 6 (direita): 111000 = 3 de baixo acesos.
void imprimirLedsColuna(uint8_t mascara) {
  for (uint8_t b = 0; b < LEDS_POR_COLUNA; b++) Serial.print(((mascara >> b) & 1) ? '1' : '0');
}

// [OP=0001 C=10 R=00 VALOR=00110010] SET 2, 50
void imprimirCamposManut(uint16_t palavra) {
  Serial.print(F("[OP="));
  imprimirBinario(palavra >> 12, 4);
  Serial.print(F(" C="));
  imprimirBinario(palavra >> 10, 2);
  Serial.print(F(" R="));
  imprimirBinario(palavra >> 8, 2);
  Serial.print(F(" VALOR="));
  imprimirBinario(palavra, 8);
  Serial.print(F("] "));
  imprimirInstrucaoManut((palavra >> 12) & 0x0F, (palavra >> 10) & 0x03, palavra & 0xFF);
}

// Reconstrói o texto a partir dos CAMPOS (nunca do texto digitado).
void imprimirInstrucaoManut(uint8_t opcode, uint8_t coluna, uint8_t valor) {
  Serial.print(MNEMONICO_MANUT[opcode]);
  switch (formatoManutencao(opcode)) {
    case MFMT_COL_NIVEL:
    case MFMT_COL_LED:
      Serial.print(' ');
      Serial.print(coluna);
      Serial.print(F(", "));
      Serial.print(valor);
      break;
    case MFMT_COLUNA:
      Serial.print(' ');
      Serial.print(coluna);
      break;
    case MFMT_TEMPO:
      Serial.print(' ');
      Serial.print(valor);
      break;
  }
}

void erroManutencao() {
  Serial.print(F("  ERRO (instrucao rejeitada, o painel nao mudou): "));
}
