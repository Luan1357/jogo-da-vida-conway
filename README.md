# Jogo da Vida de Conway: Simulação em C

## Descrição do projeto

Implementação em C do autômato celular **Jogo da Vida de Conway**. A matriz do tabuleiro é alocada dinamicamente com `malloc`/`calloc`, dimensionada a partir do cabeçalho do arquivo de entrada, e liberada ao final da execução.

A simulação usa **buffer duplo** entre gerações: o estado seguinte é sempre calculado lendo a matriz atual e escrevendo em uma matriz separada, nunca atualizando in-place. Isso garante que todas as células de uma geração sejam avaliadas a partir do mesmo estado original. Ao fim de cada geração, os ponteiros das duas matrizes são trocados, evitando cópia de dados.

O tabuleiro usa **borda morta, sem wrap-around**: vizinhos fora dos limites da matriz contam como célula morta, de modo que padrões móveis (como planadores) desaparecem ao atingir a borda em vez de reaparecer do lado oposto.

O estado inicial é lido de um arquivo `.vid`, cujo cabeçalho traz o número de linhas e colunas, seguido pelo mapa de células (`0` = morta, `1` = viva). A exibição é feita no terminal com atualização **sem flicker**, usando a sequência ANSI `\033[H` para reposicionar o cursor no topo em vez de limpar a tela a cada quadro, e células vivas destacadas em **cor ANSI verde**.

### Regras implementadas

- Célula **viva** com 2 ou 3 vizinhos vivos → sobrevive
- Célula **viva** com menos de 2 ou mais de 3 vizinhos → morre
- Célula **morta** com exatamente 3 vizinhos vivos → nasce

## Compatibilidade

Compila no Windows, Linux e macOS: a pausa entre gerações usa `Sleep()` no Windows e `nanosleep()` nos demais sistemas (selecionado por `#ifdef _WIN32`). Falhas de alocação de memória são verificadas e encerram o programa com mensagem de erro.

## Como usar

```
gcc -Wall -Wextra -o jogovida jogovida.c
./jogovida
```

O programa solicita o nome do arquivo de entrada e a quantidade de gerações a simular. Para testar, use um dos arquivos da pasta `exemplos/`:

```
Nome do arquivo: exemplos/estado2.vid
Quantidade de geracoes: 105
```

| Arquivo | Tamanho | Padrão |
| --- | --- | --- |
| `estado0.vid` | 20 x 30 | osciladores e padrões estáticos |
| `estado1.vid` | 25 x 25 | planadores |
| `estado2.vid` | 30 x 40 | glider gun |
| `estado3.vid` | 80 x 120 | grade grande com várias armas de planadores |

## Disciplina

Programação Imperativa, PUCPR, 2026

## Tecnologias utilizadas

- C

## Estrutura do repositório

- `jogovida.c`: código-fonte da simulação.
- `exemplos/`: arquivos `.vid` de estado inicial para teste.

## Contexto acadêmico

Projeto desenvolvido por **Luan Alfredo Lugarini**, estudante de Engenharia da Computação na PUCPR.
