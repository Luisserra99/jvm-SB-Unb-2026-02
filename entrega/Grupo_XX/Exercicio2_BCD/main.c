/*
 * main.c - Le dois numeros decimais, converte para BCD compactado e
 *          chama as rotinas em Assembly (bcd.asm) para somar e subtrair.
 *
 * Uso:  ./bcd          modo interativo
 *       ./bcd --test   roda os testes automaticos
 */
#include "bcd.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#define INPUT_SIZE 128

/* Converte o texto decimal digitado em BCD compactado.
   Cada algarismo lido entra nos 4 bits de baixo, empurrando os anteriores
   4 bits para a esquerda: "123" -> 0x1 -> 0x12 -> 0x123.
   Aceita zeros a esquerda. Retorna 0 se o texto for vazio, tiver mais de
   16 algarismos ou algum caractere que nao seja digito. */
static int parse_bcd(const char *text, uint64_t *value) {
    size_t n = strlen(text);
    uint64_t packed = 0;
    if (n == 0 || n > 16) return 0;
    for (size_t i = 0; i < n; ++i) {
        if (!isdigit((unsigned char)text[i])) return 0;
        packed = (packed << 4) | (uint64_t)(text[i] - '0');
    }
    *value = packed;
    return 1;
}

/* Converte BCD compactado em texto decimal, sem zeros a esquerda.
   Cada nibble vira um caractere: o nibble mais baixo (unidades) vai para
   a ultima posicao do texto. buf precisa ter 17 bytes (16 + '\0'). */
static const char *bcd_to_text(uint64_t value, char buf[17]) {
    for (int i = 15; i >= 0; --i) {
        buf[i] = (char)('0' + (value & 0x0f));
        value >>= 4;
    }
    buf[16] = '\0';
    char *p = buf;
    while (*p == '0' && p[1]) ++p;   /* pula zeros, mas deixa ao menos um */
    return p;
}

static void print_bcd(uint64_t value) {
    char buf[17];
    printf("%s", bcd_to_text(value, buf));
}

/* Mostra o prompt, le uma linha e converte para BCD. */
static int read_number(const char *prompt, uint64_t *value) {
    char input[INPUT_SIZE];
    printf("%s", prompt);
    if (!fgets(input, sizeof input, stdin)) return 0;
    input[strcspn(input, "\r\n")] = '\0';
    if (!parse_bcd(input, value)) {
        fprintf(stderr, "Entrada inválida: informe de 1 a 16 algarismos decimais.\n");
        return 0;
    }
    return 1;
}

/* Conta uma falha (retorna 1) e avisa qual teste falhou. */
static int check(int ok, const char *what) {
    if (!ok) fprintf(stderr, "FALHOU: %s\n", what);
    return ok ? 0 : 1;
}

/* Testes automaticos: casos comuns, resultado negativo, vai-um em cadeia
   (999 + 1), zeros a esquerda, maior valor possivel, overflow e entrada
   com nibble invalido (A-F). */
static int self_test(void) {
    struct test { const char *a, *b, *sum, *difference; int negative; } tests[] = {
        {"25", "13", "38", "12", 0}, {"13", "25", "38", "12", 1},
        {"999", "1", "1000", "998", 0}, {"0", "0", "0", "0", 0},
        {"1000", "1", "1001", "999", 0}, {"00025", "00013", "38", "12", 0},
        {"9999999999999999", "0", "9999999999999999", "9999999999999999", 0},
        {"5000000000000000", "4999999999999999", "9999999999999999", "1", 0}
    };
    int fails = 0;
    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
        uint64_t a, b, got;
        int neg;
        char buf[17];
        if (!parse_bcd(tests[i].a, &a) || !parse_bcd(tests[i].b, &b)) return 1;
        fails += check(bcd_add(a, b, &got) == BCD_OK &&
                       strcmp(bcd_to_text(got, buf), tests[i].sum) == 0, "soma");
        fails += check(bcd_sub(a, b, &got, &neg) == BCD_OK && neg == tests[i].negative &&
                       strcmp(bcd_to_text(got, buf), tests[i].difference) == 0, "subtração");
    }
    uint64_t out = 0x1234;
    int neg = 0;
    fails += check(bcd_add(UINT64_C(0x9999999999999999), UINT64_C(1), &out) == BCD_OVERFLOW, "overflow");
    fails += check(bcd_add(UINT64_C(0x1a), UINT64_C(0), &out) == BCD_INVALID, "add nibble inválido (a)");
    fails += check(bcd_add(UINT64_C(0), UINT64_C(0xf0), &out) == BCD_INVALID, "add nibble inválido (b)");
    fails += check(bcd_sub(UINT64_C(0x1a), UINT64_C(0), &out, &neg) == BCD_INVALID, "sub nibble inválido");
    if (fails == 0) puts("Todos os testes passaram (incluindo overflow e nibble inválido).");
    return fails ? 1 : 0;
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--test") == 0) return self_test();
    uint64_t a, b, result;
    int negative;
    if (!read_number("Primeiro número (até 16 dígitos): ", &a) ||
        !read_number("Segundo número (até 16 dígitos): ", &b)) return 1;

    int status = bcd_add(a, b, &result);
    if (status == BCD_OVERFLOW) puts("Soma: overflow (mais de 16 dígitos)");
    else if (status != BCD_OK) puts("Soma: BCD inválido");
    else { printf("Soma: "); print_bcd(result); putchar('\n'); }

    status = bcd_sub(a, b, &result, &negative);
    if (status != BCD_OK) puts("Subtração: BCD inválido");
    else {
        printf("Subtração: %s", negative ? "-" : "");
        print_bcd(result);
        putchar('\n');
    }
    return 0;
}
