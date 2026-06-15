/*
** Arquivo  : ED-lista2-nexus7-ThalesAlbertoLealDeFarias.c
** Aluno    : Thales Alberto Leal de Farias
** Turma    : Estruturas de Dados I / Ciência da Computação / Unipê / 2026.1
** Prof.    : Edkallenn Lima
** Descrição: Sistema de Gestão da Estação Espacial NEXUS-7.
**            Código original gerado por ARIA v0.9.4, auditado e corrigido
**            manualmente. Seis bugs de lógica e gerência de memória
**            identificados e corrigidos. Função calcularMediaOxigenio
**            adicionada como extensão (Fase 2).
**
** RESUMO DAS CORREÇÕES:
**
**   BUG 1 — inserirTripulante   : faltava L->cabeca = novo após novo->prox = L->cabeca.
**                                  Sem essa linha a lista nunca crescia e cada nó
**                                  alocado era imediatamente vazado (memory leak).
**
**   BUG 2 — imprimirManifesto   : faltava atual = atual->prox dentro do while.
**                                  O ponteiro nunca avançava, causando loop infinito.
**
**   BUG 3 — desempilharMissao   : use-after-free. A função retornava um ponteiro para
**                                  temp->descricao após free(temp), ou seja, apontava
**                                  para memória já liberada (dangling pointer). Corrigido
**                                  copiando a string para buffer estático antes do free.
**
**   BUG 4 — enfileirarAirlock   : condição MAX_AIRLOCK - 1 limitava a capacidade efetiva
**                                  do airlock a 3, em vez de 4. O 4º tripulante era
**                                  incorretamente rejeitado. Corrigido para MAX_AIRLOCK.
**
**   BUG 5 — removerTripulante   : faltava free(atual) após desencadear o nó.
**                                  O nó removido permanecia alocado no heap sem nenhum
**                                  ponteiro referenciando-o (memory leak).
**
**   BUG 6 — inserirFundoDeque   : faltavam duas linhas:
**                                  (a) D->cauda = novo  — cauda nunca era atualizada,
**                                      corrompendo inserções subsequentes pelo fundo.
**                                  (b) else D->frente = novo — quando o deque estava
**                                      vazio, frente nunca era definida.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_AIRLOCK 4
#define MAX_STR     50

/* ------------------------------------------------------------------ */
/*  TAD Tripulante                                                      */
/* ------------------------------------------------------------------ */
typedef struct {
    int   id;
    char  nome[MAX_STR];
    char  especialidade[MAX_STR];
    float nivel_oxigenio;   /* percentual: 0.0 a 100.0 */
} Tripulante;

/* ------------------------------------------------------------------ */
/*  Lista Encadeada — Manifesto da Tripulação                         */
/* ------------------------------------------------------------------ */
typedef struct NoLista {
    Tripulante      dados;
    struct NoLista* prox;
} NoLista;

typedef struct {
    NoLista* cabeca;
    int      tamanho;
} ListaTripulacao;

void inicializarLista(ListaTripulacao* L) {
    L->cabeca  = NULL;
    L->tamanho = 0;
}

/*
 * BUG 1 CORRIGIDO:
 * A linha L->cabeca = novo estava ausente. Sem ela, L->cabeca nunca
 * era atualizada para apontar para o novo nó. Cada nó inserido era
 * alocado, tinha novo->prox ajustado para o antigo cabeca, mas a lista
 * em si continuava apontando para o nó anterior (ou NULL), perdendo a
 * referência ao recém-criado imediatamente. Resultado: lista sempre vazia
 * + memory leak em cada inserção.
 */
void inserirTripulante(ListaTripulacao* L, Tripulante t) {
    NoLista* novo = (NoLista*) malloc(sizeof(NoLista));
    if (!novo) { printf("Erro de alocacao.\n"); return; }
    novo->dados = t;
    novo->prox  = L->cabeca;
    L->cabeca   = novo;          /* BUG 1 CORRIGIDO: atualiza a cabeça para o novo nó */
    L->tamanho++;
}

/*
 * BUG 5 CORRIGIDO:
 * Após desencadear o nó da lista (ajustando os ponteiros do predecessor
 * e/ou da cabeça para pular 'atual'), a função não chamava free(atual).
 * O nó removido ficava alocado no heap sem nenhum ponteiro referenciando-o,
 * impossível de liberar — memory leak a cada remoção.
 */
int removerTripulante(ListaTripulacao* L, int id) {
    NoLista* atual    = L->cabeca;
    NoLista* anterior = NULL;
    while (atual != NULL && atual->dados.id != id) {
        anterior = atual;
        atual    = atual->prox;
    }
    if (!atual) return 0;
    if (!anterior) L->cabeca      = atual->prox;
    else           anterior->prox = atual->prox;
    free(atual);                 /* BUG 5 CORRIGIDO: libera a memória do nó removido */
    L->tamanho--;
    return 1;
}

/*
 * BUG 2 CORRIGIDO:
 * A instrução atual = atual->prox estava ausente dentro do corpo do while.
 * O ponteiro 'atual' nunca avançava para o próximo nó: a condição
 * atual != NULL era permanentemente verdadeira, imprimindo o mesmo nó
 * indefinidamente em loop infinito.
 */
void imprimirManifesto(ListaTripulacao* L) {
    NoLista* atual = L->cabeca;
    printf("\n=== MANIFESTO DA TRIPULACAO ===\n");
    if (!atual) { printf("(vazio)\n"); return; }
    while (atual != NULL) {
        printf("ID %02d | %-20s | %-12s | O2: %5.1f%%\n",
               atual->dados.id,
               atual->dados.nome,
               atual->dados.especialidade,
               atual->dados.nivel_oxigenio);
        atual = atual->prox;     /* BUG 2 CORRIGIDO: avança o ponteiro a cada iteração */
    }
}

/* ------------------------------------------------------------------ */
/*  Fase 2 — Extensão: calcularMediaOxigenio                         */
/* ------------------------------------------------------------------ */
/*
 * Percorre o manifesto completo e retorna a média aritmética do campo
 * nivel_oxigenio de todos os tripulantes. Lista vazia retorna 0.0f
 * e exibe mensagem informativa.
 *
 * Exemplo com os três tripulantes do main():
 *   (98.5 + 95.0 + 99.1) / 3 = 292.6 / 3 = 97.53
 */
float calcularMediaOxigenio(ListaTripulacao* L) {
    if (!L->cabeca) {
        printf("Lista vazia. Nao ha tripulantes para calcular a media.\n");
        return 0.0f;
    }
    NoLista* atual  = L->cabeca;
    float    soma   = 0.0f;
    int      qtd    = 0;
    while (atual != NULL) {
        soma += atual->dados.nivel_oxigenio;
        qtd++;
        atual = atual->prox;
    }
    return soma / (float)qtd;
}

/* ------------------------------------------------------------------ */
/*  Pilha — Histórico de Missões                                      */
/* ------------------------------------------------------------------ */
typedef struct NoPilha {
    char            descricao[100];
    int             duracao_h;
    struct NoPilha* prox;
} NoPilha;

typedef struct {
    NoPilha* topo;
    int      tamanho;
} PilhaMissoes;

void inicializarPilha(PilhaMissoes* P) {
    P->topo    = NULL;
    P->tamanho = 0;
}

void empilharMissao(PilhaMissoes* P, const char* desc, int horas) {
    NoPilha* novo = (NoPilha*) malloc(sizeof(NoPilha));
    if (!novo) { printf("Erro de alocacao.\n"); return; }
    strncpy(novo->descricao, desc, 99);
    novo->descricao[99] = '\0';
    novo->duracao_h = horas;
    novo->prox = P->topo;
    P->topo    = novo;
    P->tamanho++;
}

/*
 * BUG 3 CORRIGIDO:
 * O código original fazia:
 *   char* resultado = temp->descricao;  (aponta para DENTRO de temp)
 *   free(temp);                          (libera temp — incluindo descricao)
 *   return resultado;                    (dangling pointer! memória já liberada)
 *
 * Isso é use-after-free: o ponteiro retornado apontava para uma região
 * de memória devolvida ao heap. Qualquer leitura posterior é comportamento
 * indefinido.
 *
 * Correção: copiar a string para um buffer estático ANTES de free(temp),
 * garantindo que o dado sobreviva à liberação do nó.
 *
 * Nota: buffer estático é suficiente para uso em main() com chamada única.
 */
char* desempilharMissao(PilhaMissoes* P) {
    if (!P->topo) { printf("Historico vazio.\n"); return NULL; }
    NoPilha* temp = P->topo;
    P->topo       = temp->prox;

    static char resultado[100];            /* BUG 3 CORRIGIDO: buffer sobrevive ao free */
    strncpy(resultado, temp->descricao, 99);
    resultado[99] = '\0';

    free(temp);                            /* agora é seguro liberar o nó */
    P->tamanho--;
    return resultado;                      /* retorna ponteiro válido */
}

/* ------------------------------------------------------------------ */
/*  Fila Estática Circular — Câmara de Descompressão (Airlock)       */
/* ------------------------------------------------------------------ */
typedef struct {
    Tripulante dados[MAX_AIRLOCK];
    int        inicio;
    int        fim;
    int        tamanho;
} FilaAirlock;

void inicializarFilaAirlock(FilaAirlock* F) {
    F->inicio  = 0;
    F->fim     = 0;
    F->tamanho = 0;
}

/*
 * BUG 4 CORRIGIDO:
 * A condição original era F->tamanho >= MAX_AIRLOCK - 1, ou seja,
 * F->tamanho >= 3 para MAX_AIRLOCK = 4. Isso rejeitava a 4ª inserção
 * (quando tamanho já era 3), limitando a capacidade efetiva a 3 quando
 * deveria ser 4. O 4º tripulante (Sgt. Vasquez) era barrado incorretamente.
 *
 * Rastreamento com o bug:
 *   t1: tamanho=0, 0>=3? Não → aceito. tamanho=1.
 *   t2: tamanho=1, 1>=3? Não → aceito. tamanho=2.
 *   t3: tamanho=2, 2>=3? Não → aceito. tamanho=3.
 *   t4: tamanho=3, 3>=3? SIM → REJEITADO.  ← deveria caber (capacidade = 4)
 *   t5: tamanho=3, 3>=3? SIM → REJEITADO.  ← corretamente rejeitado com a correção
 *
 * Correção: usar F->tamanho >= MAX_AIRLOCK.
 */
int enfileirarAirlock(FilaAirlock* F, Tripulante t) {
    if (F->tamanho >= MAX_AIRLOCK) {       /* BUG 4 CORRIGIDO: era MAX_AIRLOCK - 1 */
        printf("Airlock cheio. Capacidade maxima: %d tripulantes.\n", MAX_AIRLOCK);
        return 0;
    }
    F->dados[F->fim] = t;
    F->fim           = (F->fim + 1) % MAX_AIRLOCK;
    F->tamanho++;
    return 1;
}

int desenfileirarAirlock(FilaAirlock* F, Tripulante* t) {
    if (F->tamanho == 0) { printf("Airlock vazio.\n"); return 0; }
    *t        = F->dados[F->inicio];
    F->inicio = (F->inicio + 1) % MAX_AIRLOCK;
    F->tamanho--;
    return 1;
}

/* ------------------------------------------------------------------ */
/*  Deque Dinâmico — Central de Suprimentos                          */
/* ------------------------------------------------------------------ */
typedef struct NoDeque {
    char            item[80];
    int             prioridade;
    struct NoDeque* prox;
    struct NoDeque* ant;
} NoDeque;

typedef struct {
    NoDeque* frente;
    NoDeque* cauda;
    int      tamanho;
} DequeSuprimentos;

void inicializarDeque(DequeSuprimentos* D) {
    D->frente  = NULL;
    D->cauda   = NULL;
    D->tamanho = 0;
}

void inserirFrenteDeque(DequeSuprimentos* D, const char* item, int prio) {
    NoDeque* novo = (NoDeque*) malloc(sizeof(NoDeque));
    if (!novo) return;
    strncpy(novo->item, item, 79);
    novo->item[79]   = '\0';
    novo->prioridade = prio;
    novo->ant  = NULL;
    novo->prox = D->frente;
    if (D->frente) D->frente->ant = novo;
    else           D->cauda = novo;   /* deque vazio: cauda também aponta para novo */
    D->frente  = novo;
    D->tamanho++;
}

/*
 * BUG 6 CORRIGIDO:
 * Faltavam duas instruções essenciais:
 *
 * (a) else { D->frente = novo; }
 *     Quando o deque está vazio (D->cauda == NULL), o novo nó deve ser
 *     referenciado tanto por D->frente quanto por D->cauda. Sem o else,
 *     inserções em deque vazio pelo fundo deixavam D->frente como NULL,
 *     tornando o deque aparentemente vazio.
 *
 * (b) D->cauda = novo;
 *     Após cada inserção pelo fundo, D->cauda deve avançar para o novo
 *     nó. Sem essa linha, D->cauda ficava obsoleta (apontando para o
 *     nó anterior), e a próxima inserção pelo fundo sobrescrevia
 *     D->cauda->prox do nó errado, corrompendo a cadeia e silenciosamente
 *     perdendo os nós intermediários (memory leak + perda de dados).
 *
 * Rastreamento do bug no main():
 *   inserirFrenteDeque("Oxigenio Liquido"):  frente→[Oxig.], cauda→[Oxig.]
 *   inserirFundoDeque("Racao Espacial"):     [Oxig.]→[Racao], mas cauda ainda→[Oxig.]
 *   inserirFundoDeque("Combustivel Xenon"):  D->cauda→[Oxig.] (obsoleto!),
 *                                            D->cauda->prox=novo sobrescreve [Oxig.]→prox,
 *                                            [Racao Espacial] é perdido silenciosamente.
 */
void inserirFundoDeque(DequeSuprimentos* D, const char* item, int prio) {
    NoDeque* novo = (NoDeque*) malloc(sizeof(NoDeque));
    if (!novo) return;
    strncpy(novo->item, item, 79);
    novo->item[79]   = '\0';
    novo->prioridade = prio;
    novo->prox = NULL;
    novo->ant  = D->cauda;
    if (D->cauda) {
        D->cauda->prox = novo;
    } else {
        D->frente = novo;        /* BUG 6 CORRIGIDO (parte 1): deque vazio */
    }
    D->cauda   = novo;           /* BUG 6 CORRIGIDO (parte 2): atualiza cauda */
    D->tamanho++;
}

void imprimirDeque(DequeSuprimentos* D) {
    NoDeque* atual = D->frente;
    printf("\n=== CENTRAL DE SUPRIMENTOS ===\n");
    if (!atual) { printf("(sem pedidos)\n"); return; }
    while (atual) {
        printf("[P%d] %s\n", atual->prioridade, atual->item);
        atual = atual->prox;
    }
}

/* ------------------------------------------------------------------ */
/*  main                                                               */
/* ------------------------------------------------------------------ */
int main(void) {

    ListaTripulacao  manifesto;
    PilhaMissoes     historico;
    FilaAirlock      airlock;
    DequeSuprimentos suprimentos;

    inicializarLista      (&manifesto);
    inicializarPilha      (&historico);
    inicializarFilaAirlock(&airlock);
    inicializarDeque      (&suprimentos);

    /* tripulantes de teste */
    Tripulante t1 = {1, "Cmdt. Ripley",    "Comandante", 98.5f};
    Tripulante t2 = {2, "Eng. Spock",      "Engenharia",  95.0f};
    Tripulante t3 = {3, "Dr. McCoy",       "Medicina",    99.1f};
    Tripulante t4 = {4, "Sgt. Vasquez",    "Seguranca",   97.3f};
    Tripulante t5 = {5, "Pilot. Han Solo", "Navegacao",   96.0f};

    /* manifesto */
    inserirTripulante(&manifesto, t1);
    inserirTripulante(&manifesto, t2);
    inserirTripulante(&manifesto, t3);
    imprimirManifesto(&manifesto);

    /* Fase 2: média de oxigênio da tripulação */
    /* Cálculo: (98.5 + 95.0 + 99.1) / 3 = 292.6 / 3 = 97.53 */
    printf("Media de oxigenio da tripulacao: %.2f%%\n",
           calcularMediaOxigenio(&manifesto));

    /* missões */
    empilharMissao(&historico, "Reconhecimento LV-426",  72);
    empilharMissao(&historico, "Reparo Painel Solar B",   8);
    empilharMissao(&historico, "Coleta Amostras Titan",  24);

    char* ultima = desempilharMissao(&historico);
    printf("\nUltima missao registrada: %s\n", ultima);

    /* airlock — capacidade correta: 4 tripulantes */
    enfileirarAirlock(&airlock, t1);   /* aceito: tamanho=1 */
    enfileirarAirlock(&airlock, t2);   /* aceito: tamanho=2 */
    enfileirarAirlock(&airlock, t3);   /* aceito: tamanho=3 */
    enfileirarAirlock(&airlock, t4);   /* aceito: tamanho=4 (corrigido — era rejeitado) */
    enfileirarAirlock(&airlock, t5);   /* rejeitado: airlock cheio */

    /* suprimentos */
    inserirFrenteDeque(&suprimentos, "Oxigenio Liquido",  1);
    inserirFundoDeque (&suprimentos, "Racao Espacial",    3);
    inserirFundoDeque (&suprimentos, "Combustivel Xenon", 2);
    imprimirDeque(&suprimentos);

    return 0;
}
