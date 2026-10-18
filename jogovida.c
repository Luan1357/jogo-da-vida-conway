
/* REGRAS:
 *   Celula VIVA  + 2 ou 3 vizinhos -> SOBREVIVE
 *   Celula VIVA  + < 2 ou > 3      -> MORRE
 *   Celula MORTA + exatamente 3    -> NASCE
 *
 * BORDA MORTA: vizinhos fora da matriz contam como 0.
 * Sem wrap-around: planadores somem ao atingir a borda.
 */

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>   /* Sleep() */
#else
#include <time.h>      /* nanosleep() */
#endif

/* Cores ANSI (bonus: celulas vivas exibidas em verde) */
#define COR_VERDE "\033[32m"
#define COR_RESET "\033[0m"

/* =====================================================
   pausar: aguarda 'ms' milissegundos
   (Sleep() no Windows, nanosleep() no Linux/macOS)
   ===================================================== */
void pausar(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
#endif
}

/* =====================================================
   alocarMatriz: aloca int** com malloc/calloc
   - malloc cria o vetor de ponteiros (um por linha)
   - calloc cria cada linha como vetor de ints, ja zerado
   ===================================================== */
int** alocarMatriz(int linhas, int colunas) {
    int i;
    int **m = (int**) malloc(linhas * sizeof(int*));
    if (m == NULL) {
        printf("Erro: falha ao alocar memoria.\n");
        exit(1);
    }
    for (i = 0; i < linhas; i++) {
        m[i] = (int*) calloc(colunas, sizeof(int));
        if (m[i] == NULL) {
            printf("Erro: falha ao alocar memoria.\n");
            exit(1);
        }
    }
    return m;
}

/* =====================================================
   liberarMatriz: libera memoria na ordem correta
   1. cada linha individualmente
   2. o vetor de ponteiros
   ===================================================== */
void liberarMatriz(int **m, int linhas) {
    int i;
    for (i = 0; i < linhas; i++) {
        free(m[i]);
    }
    free(m);
}

/* =====================================================
   lerDimensoes: abre o arquivo so para ler o cabecalho
   Linha 1 = numero de linhas, Linha 2 = numero de colunas.
   Precisamos disso ANTES de alocar a matriz.
   Retorna 1 se ok, 0 se o arquivo nao existir.
   ===================================================== */
int lerDimensoes(const char *nome, int *linhas, int *colunas) {
    FILE *f = fopen(nome, "r");
    if (f == NULL) {
        printf("Erro: arquivo '%s' nao encontrado.\n", nome);
        return 0;
    }
    fscanf(f, "%d %d", linhas, colunas);
    fclose(f);
    return 1;
}

/* =====================================================
   lerArquivo: preenche a matriz ja alocada com os dados
   Ignora \r, \n e qualquer char que nao seja '0' ou '1'.
   Truque: ch - '0' converte '0'->0 e '1'->1 (tabela ASCII).
   ch e int (nao char) para detectar EOF corretamente.
   ===================================================== */
void lerArquivo(const char *nome, int **m, int linhas, int colunas) {
    FILE *f = fopen(nome, "r");
    int temp, ch;
    int i = 0, j = 0;

    fscanf(f, "%d %d", &temp, &temp); /* pula o cabecalho */

    while ((ch = fgetc(f)) != EOF && i < linhas) {
        if (ch == '0' || ch == '1') {
            m[i][j] = ch - '0';
            j++;
            if (j >= colunas) {
                j = 0;
                i++;
            }
        }
        /* \r, \n, espacos: ignorados silenciosamente */
    }

    fclose(f);
}

/* =====================================================
   contarVizinhos: conta vizinhos vivos de [lin][col]
   Percorre os 8 deslocamentos (di, dj de -1 a +1).
   Celulas fora dos limites = borda morta = contam 0.
   Sem wrap: nao da a volta nas bordas.
   ===================================================== */
int contarVizinhos(int **m, int linhas, int colunas, int lin, int col) {
    int vivos = 0;
    int di, dj, ni, nj;

    for (di = -1; di <= 1; di++) {
        for (dj = -1; dj <= 1; dj++) {
            if (di == 0 && dj == 0) continue; /* pula a propria celula */
            ni = lin + di;
            nj = col + dj;
            if (ni >= 0 && ni < linhas && nj >= 0 && nj < colunas) {
                vivos += m[ni][nj];
            }
        }
    }
    return vivos;
}

/* =====================================================
   proximaGeracao: aplica as regras de Conway
   Le SEMPRE de 'atual', escreve SEMPRE em 'proxima'.
   Nunca atualiza in-place: todas as celulas sao calculadas
   com o estado original antes de qualquer mudanca.
   ===================================================== */
void proximaGeracao(int **atual, int **proxima, int linhas, int colunas) {
    int i, j, v;

    for (i = 0; i < linhas; i++) {
        for (j = 0; j < colunas; j++) {
            v = contarVizinhos(atual, linhas, colunas, i, j);
            if (atual[i][j] == 1) {
                /* viva: sobrevive com 2 ou 3 vizinhos */
                proxima[i][j] = (v == 2 || v == 3) ? 1 : 0;
            } else {
                /* morta: nasce com exatamente 3 vizinhos */
                proxima[i][j] = (v == 3) ? 1 : 0;
            }
        }
    }
}

/* =====================================================
   contarVivas: soma todas as celulas com valor 1
   ===================================================== */
int contarVivas(int **m, int linhas, int colunas) {
    int total = 0, i, j;
    for (i = 0; i < linhas; i++) {
        for (j = 0; j < colunas; j++) {
            total += m[i][j];
        }
    }
    return total;
}

/* =====================================================
   exibirMatriz: imprime o estado atual do jogo
   \033[H move o cursor pro topo sem apagar a tela,
   evitando o piscar (flicker) entre geracoes.
   Celula viva = '#' em verde (bonus ANSI).
   Celula morta = ' ' (espaco).
   delayMs: delay configuravel por parametro (bonus).
   ===================================================== */
void exibirMatriz(int **m, int linhas, int colunas,
                  int geracao, int vivas, int delayMs) {
    int i, j;

    printf("\033[H");
    printf("Geracao: %d | Celulas vivas: %d\n", geracao, vivas);

    for (i = 0; i < linhas; i++) {
        for (j = 0; j < colunas; j++) {
            if (m[i][j] == 1) {
                printf(COR_VERDE "#" COR_RESET);
            } else {
                printf(" ");
            }
        }
        printf("\n");
    }

    pausar(delayMs);
}

int main() {
    char nome[256];
    int geracoes, linhas, colunas, g;
    int delayMs = 400; /* 400ms padrao, configuravel via delayMs */
    int **atual, **proxima, **tmp;

    printf("Nome do arquivo: ");
    scanf("%255s", nome);

    printf("Quantidade de geracoes: ");
    scanf("%d", &geracoes);

    /* le dimensoes antes de alocar (tamanho so e conhecido aqui) */
    if (!lerDimensoes(nome, &linhas, &colunas)) {
        return 1;
    }

    /* aloca os dois buffers com as dimensoes corretas */
    atual   = alocarMatriz(linhas, colunas);
    proxima = alocarMatriz(linhas, colunas);

    /* preenche o estado inicial a partir do arquivo */
    lerArquivo(nome, atual, linhas, colunas);

    /* limpa a tela uma vez antes de comecar */
    printf("\033[2J\033[H");

    /* loop principal: exatamente N geracoes */
    for (g = 1; g <= geracoes; g++) {
        exibirMatriz(atual, linhas, colunas,
                     g, contarVivas(atual, linhas, colunas), delayMs);

        proximaGeracao(atual, proxima, linhas, colunas);

        /* troca os ponteiros: proxima vira atual, sem copiar dados */
        tmp     = atual;
        atual   = proxima;
        proxima = tmp;
    }

    liberarMatriz(atual,   linhas);
    liberarMatriz(proxima, linhas);

    printf("Fim da simulacao!\n");
    return 0;
}
