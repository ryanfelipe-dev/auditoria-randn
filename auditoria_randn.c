/*
 Trabalho Individual - Auditoria da funcao randn
 Laboratorio de Programacao - IFCE
 Compilacao: gcc auditoria_randn.c -o auditoria_randn -lm
 Execucao: ./auditoria_randn
*/
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define QTD 100000
#define CLASSES 10
#define INICIO 0
#define LARGURA 10

typedef int (*Gerador)(void);

int soma12(void);
int randn(void);
void preencherVetor(int *v, int n, int inicio, int qtd, Gerador gerador);
void preencherVetorOriginal(int *v, int n, int inicio, int qtd, Gerador gerador);
void exibirHistograma(const int *v, int n, int classes, const char *titulo);

int soma12(void) {
    double s = 0.0;
    int k;
    for (k = 0; k < 12; k++)
        s += rand() / (RAND_MAX + 1.0);
    return (int)(s / 12.0 * RAND_MAX);
}

/* Gerador gaussiano baseado em Box-Muller.
   Media aproximada: RAND_MAX/2; desvio padrao: RAND_MAX/6.
   Os extremos sao limitados ao intervalo aceito por rand(). */
int randn(void) {
    static int tem_reserva = 0;
    static double reserva;
    double z;

    if (tem_reserva) {
        tem_reserva = 0;
        z = reserva;
    } else {
        double u1, u2, r, ang;
        do {
            u1 = rand() / (RAND_MAX + 1.0);
        } while (u1 <= 0.0);
        u2 = rand() / (RAND_MAX + 1.0);

        r = sqrt(-2.0 * log(u1));
        ang = 2.0 * 3.14159265358979323846 * u2;
        z = r * cos(ang);
        reserva = r * sin(ang);
        tem_reserva = 1;
    }

    {
        double valor = RAND_MAX / 2.0 + z * (RAND_MAX / 6.0);
        if (valor < 0.0) valor = 0.0;
        if (valor > RAND_MAX) valor = RAND_MAX;
        return (int)valor;
    }
}

/* Versao corrigida: escala o resultado do gerador para [inicio, inicio+qtd).
   Assim, a forma da distribuicao e preservada, sem dobrar os valores com modulo. */
void preencherVetor(int *v, int n, int inicio, int qtd, Gerador gerador) {
    int k;
    for (k = 0; k < n; k++) {
        double fracao = gerador() / (RAND_MAX + 1.0);
        int deslocamento = (int)(fracao * qtd);
        if (deslocamento >= qtd) deslocamento = qtd - 1;
        *(v + k) = inicio + deslocamento;
    }
}

/* Reproducao da linha original da aula: gerador() % qtd. */
void preencherVetorOriginal(int *v, int n, int inicio, int qtd, Gerador gerador) {
    int k;
    for (k = 0; k < n; k++)
        *(v + k) = inicio + gerador() % qtd;
}

/* Histograma generico: divide a faixa observada em 'classes' intervalos.
   Cada barra tem no maximo 60 asteriscos. */
void exibirHistograma(const int *v, int n, int classes, const char *titulo) {
    int menor, maior, i, c;
    int *freq;
    int maiorFreq = 0;
    double largura, limiteInf, limiteSup;

    if (n <= 0 || classes <= 0) return;

    menor = maior = *v;
    for (i = 1; i < n; i++) {
        if (*(v + i) < menor) menor = *(v + i);
        if (*(v + i) > maior) maior = *(v + i);
    }

    freq = (int *)calloc((size_t)classes, sizeof(int));
    if (freq == NULL) {
        fprintf(stderr, "Erro ao alocar memoria para o histograma.\n");
        exit(EXIT_FAILURE);
    }

    for (i = 0; i < n; i++) {
        int indice;
        if (maior == menor) indice = 0;
        else indice = (int)(((double)(*(v + i) - menor) /
                            ((double)maior - menor + 1.0)) * classes);
        if (indice < 0) indice = 0;
        if (indice >= classes) indice = classes - 1;
        freq[indice]++;
        if (freq[indice] > maiorFreq) maiorFreq = freq[indice];
    }

    printf("\n=== %s ===\n", titulo);
    largura = ((double)maior - menor + 1.0) / classes;
    for (c = 0; c < classes; c++) {
        int estrelas = maiorFreq ? (int)round((double)freq[c] * 60.0 / maiorFreq) : 0;
        limiteInf = menor + c * largura;
        limiteSup = menor + (c + 1) * largura;
        printf("[%6.2f, %6.2f) | ", limiteInf, limiteSup);
        for (i = 0; i < estrelas; i++) putchar('*');
        printf(" (%d)\n", freq[c]);
    }

    free(freq);
}

int main(void) {
    int *vet = (int *)malloc(QTD * sizeof(int));
    if (vet == NULL) {
        fprintf(stderr, "Erro ao alocar vetor.\n");
        return EXIT_FAILURE;
    }

    srand((unsigned)time(NULL));

    preencherVetor(vet, QTD, INICIO, LARGURA, rand);
    exibirHistograma(vet, QTD, CLASSES, "rand() - distribuicao uniforme");

    preencherVetor(vet, QTD, INICIO, LARGURA, soma12);
    exibirHistograma(vet, QTD, CLASSES, "soma12() - distribuicao aproximadamente normal");

    preencherVetorOriginal(vet, QTD, INICIO, LARGURA, randn);
    exibirHistograma(vet, QTD, CLASSES, "randn() original com operador %");

    preencherVetor(vet, QTD, INICIO, LARGURA, randn);
    exibirHistograma(vet, QTD, CLASSES, "randn() corrigido por escalonamento");

    free(vet);
    return 0;
}
