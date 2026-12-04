#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "agm.h"
#include "candidato_fibra.h"
#include "coloracao.h"
#include "grafo.h"
#include "interferencia.h"
#include "medicao.h"
#include "memoria_contador.h"

/* Verifica que os algoritmos e as estruturas da Fase II liberam tudo o que
 * alocam (issue #90), inclusive quando uma alocacao falha no meio do caminho.
 *
 * Cada cenario roda assim: (1) uma rodada de aquecimento, porque a biblioteca
 * C guarda blocos internos no primeiro uso do printf; (2) uma rodada limpa,
 * que nao pode deixar nenhum bloco vivo e que conta quantas alocacoes o
 * algoritmo faz; (3) uma rodada para cada alocacao, com a falha daquela
 * alocacao simulada: o algoritmo pode falhar, mas nao pode vazar. */

#define ARQUIVO_MEDICAO "build/teste_vazamentos_medicao.csv"
#define ANTENAS_GRANDE 130U /* passa da capacidade inicial de 128 do grafo */
#define ANTENAS_MEIO 65U

typedef Grafo *(*Preparo)(EstruturaGrafo estrutura);
typedef void (*Execucao)(Grafo **grafo, EstruturaGrafo estrutura);

typedef struct {
    const char *nome;
    Preparo preparar; /* NULL: a execucao parte sem grafo e o cria */
    Execucao executar;
    /* 1 quando o cenario pode nao fazer nenhuma alocacao contada. O --wrap so
     * intercepta o malloc do codigo do projeto: fora do Windows o utf8_fopen e
     * apenas `return fopen(...)` e quem aloca e a biblioteca C, invisivel aqui.
     * Sem esta marca o cenario do CSV falha em toda plataforma que nao seja
     * Windows. */
    int pode_nao_alocar;
} Cenario;

static const char *cenario_atual = "";
static EstruturaGrafo estrutura_atual = GRAFO_LISTA_ADJACENCIA;
static size_t falha_atual = 0U;
static uint32_t semente = 1U;

static const char *nome_estrutura(EstruturaGrafo estrutura)
{
    switch (estrutura) {
        case GRAFO_LISTA_ADJACENCIA: return "lista";
        case GRAFO_MATRIZ_ADJACENCIA: return "matriz";
        case GRAFO_ESTRUTURA_CONJUNTA: break;
    }
    return "conjunta";
}

static void reportar(const char *detalhe)
{
    fprintf(stderr, "FALHOU [%s, %s]: %s (alocacao com falha simulada: %zu, "
        "0 = nenhuma; blocos vivos: %ld)\n", cenario_atual,
        nome_estrutura(estrutura_atual), detalhe, falha_atual, memoria_vivas());
    exit(1);
}

/* --- Preparo dos grafos (sem falhas simuladas) --------------------------- */

static Grafo *criar_antenas(EstruturaGrafo estrutura, size_t quantidade)
{
    Grafo *grafo = grafo_criar_com_estrutura(estrutura);
    size_t i;

    if (grafo == NULL) reportar("preparo: grafo_criar_com_estrutura falhou");
    for (i = 0U; i < quantidade; ++i)
        if (grafo_adicionar_antena(grafo, 724U, 2U, 10U,
                (unsigned long long)i + 1U, 0.0, (double)i * 0.001,
                1000.0) != (int)i)
            reportar("preparo: grafo_adicionar_antena falhou");
    return grafo;
}

static void ligar(Grafo *grafo, size_t a, size_t b)
{
    Vertice va, vb;

    if (!grafo_obter_vertice(grafo, a, &va) ||
        !grafo_obter_vertice(grafo, b, &vb) ||
        !grafo_adicionar_aresta_ponderada(grafo, a, b,
            grafo_distancia_km(va.coordenadas, vb.coordenadas)))
        reportar("preparo: nao foi possivel ligar duas antenas");
}

/* Duas arvores (0..64 e 65..129) com algumas cordas dentro de cada uma. */
static Grafo *preparar_duas_arvores(EstruturaGrafo estrutura)
{
    Grafo *grafo = criar_antenas(estrutura, ANTENAS_GRANDE);
    size_t i;

    for (i = 0U; i + 1U < ANTENAS_GRANDE; ++i)
        if (i + 1U != ANTENAS_MEIO) ligar(grafo, i, i + 1U);
    for (i = 0U; i + 2U < ANTENAS_GRANDE; i += 5U)
        if ((i < ANTENAS_MEIO) == (i + 2U < ANTENAS_MEIO))
            ligar(grafo, i, i + 2U);
    return grafo;
}

/* Grafo pseudoaleatorio, sempre o mesmo: cada par vira aresta com chance 1/2. */
static Grafo *criar_aleatorio(EstruturaGrafo estrutura, size_t quantidade)
{
    Grafo *grafo = criar_antenas(estrutura, quantidade);
    size_t i, j;

    semente = 12345U;
    for (i = 0U; i < quantidade; ++i)
        for (j = i + 1U; j < quantidade; ++j) {
            semente = semente * 1664525U + 1013904223U;
            if (((semente >> 24) & 1U) != 0U &&
                !grafo_adicionar_aresta(grafo, i, j))
                reportar("preparo: grafo_adicionar_aresta falhou");
        }
    return grafo;
}

static Grafo *preparar_aleatorio_pequeno(EstruturaGrafo estrutura)
{
    return criar_aleatorio(estrutura, 12U);
}

static Grafo *preparar_aleatorio_medio(EstruturaGrafo estrutura)
{
    return criar_aleatorio(estrutura, 40U);
}

/* Dificil para a coloracao exata: nao termina antes de qualquer limite curto. */
static Grafo *preparar_aleatorio_denso(EstruturaGrafo estrutura)
{
    return criar_aleatorio(estrutura, 60U);
}

static Grafo *preparar_antenas_sem_arestas(EstruturaGrafo estrutura)
{
    return criar_antenas(estrutura, 40U);
}

/* --- Execucao dos cenarios (com a falha simulada armada) ------------------ */

/* Estruturas com peso: cria, passa da capacidade inicial e usa as consultas
 * que alocam. O grafo e destruido pela rodada. */
static void executar_construcao(Grafo **grafo, EstruturaGrafo estrutura)
{
    size_t i, componentes;
    EstimativaMemoriaGrafo memoria;

    *grafo = grafo_criar_com_estrutura(estrutura);
    if (*grafo == NULL) return;
    for (i = 0U; i < ANTENAS_GRANDE; ++i)
        (void)grafo_adicionar_antena(*grafo, 724U, 2U, 10U,
            (unsigned long long)i + 1U, 0.0, (double)i * 0.001, 1000.0);
    for (i = 0U; i + 1U < ANTENAS_GRANDE; ++i) {
        Vertice a, b;
        if (grafo_obter_vertice(*grafo, i, &a) &&
            grafo_obter_vertice(*grafo, i + 1U, &b))
            (void)grafo_adicionar_aresta_ponderada(*grafo, i, i + 1U,
                grafo_distancia_km(a.coordenadas, b.coordenadas));
    }
    (void)grafo_contar_componentes(*grafo, &componentes);
    (void)grafo_estimar_memoria(*grafo, &memoria);
    (void)grafo_peso_total(*grafo);
}

/* Vetor de arestas, Union-Find e a floresta de Kruskal. */
static void executar_kruskal(Grafo **grafo, EstruturaGrafo estrutura)
{
    Grafo *floresta = NULL;
    RelatorioAGM relatorio;
    Aresta *arestas = NULL;
    size_t quantidade = 0U;
    ConjuntosDisjuntos *conjuntos;

    (void)estrutura;
    if (agm_kruskal(*grafo, &floresta, &relatorio)) grafo_destruir(floresta);
    else if (floresta != NULL)
        reportar("agm_kruskal falhou mas deixou uma floresta em *floresta");
    if (agm_extrair_arestas_ordenadas(*grafo, &arestas, &quantidade))
        free(arestas);
    else if (arestas != NULL)
        reportar("agm_extrair_arestas_ordenadas falhou e deixou um vetor");
    conjuntos = conjuntos_disjuntos_criar(300U);
    if (conjuntos != NULL) {
        (void)conjuntos_disjuntos_union(conjuntos, 1U, 2U);
        (void)conjuntos_disjuntos_find(conjuntos, 2U);
        conjuntos_disjuntos_destruir(conjuntos);
    }
}

/* Vetores de cores, validacao e mapeamento de canais, nas duas ordens. */
static void executar_coloracoes(Grafo **grafo, EstruturaGrafo estrutura)
{
    static const OrdemColoracao ordens[2] = {
        COLORACAO_ORDEM_NATURAL, COLORACAO_WELSH_POWELL
    };
    PlanoFrequencias plano = {2400.0, 20.0};
    ResultadoColoracao resultado;
    ValidacaoColoracao validacao;
    ComparacaoColoracao comparacao;
    CanalFrequencia *canais = NULL;
    int erro = 0;
    size_t i;

    (void)estrutura;
    for (i = 0U; i < 2U; ++i) {
        if (!coloracao_gulosa_ordem(*grafo, ordens[i], &resultado)) continue;
        (void)coloracao_validar(*grafo, &resultado, &validacao);
        (void)coloracao_mapear_canais(&resultado, plano, &canais, &erro);
        free(canais);
        canais = NULL;
        coloracao_liberar(&resultado);
    }
    (void)coloracao_comparar_ordens(*grafo, &comparacao);
}

/* Backtracking: conclui e, em seguida, para pelo limite de tamanho. */
static void executar_exata(Grafo **grafo, EstruturaGrafo estrutura)
{
    LimitesColoracaoExata limite_tamanho = {5U, 0.0};
    ResultadoColoracao resultado;
    InfoColoracaoExata info;

    (void)estrutura;
    (void)coloracao_exata(*grafo, NULL, &resultado, &info);
    coloracao_liberar(&resultado);
    if (coloracao_exata(*grafo, &limite_tamanho, &resultado, &info) !=
        COLORACAO_EXATA_LIMITE_TAMANHO)
        reportar("o limite de tamanho deveria impedir a busca exata");
    coloracao_liberar(&resultado);
}

/* Backtracking interrompido pelo limite de tempo. */
static void executar_exata_interrompida(Grafo **grafo, EstruturaGrafo estrutura)
{
    LimitesColoracaoExata limites = {0U, 1e-9};
    ResultadoColoracao resultado;
    InfoColoracaoExata info;

    (void)estrutura;
    (void)coloracao_exata(*grafo, &limites, &resultado, &info);
    coloracao_liberar(&resultado);
}

static void executar_interferencia(Grafo **grafo, EstruturaGrafo estrutura)
{
    RelatorioInterferencia relatorio;

    (void)estrutura;
    (void)interferencia_construir(*grafo, &relatorio);
}

static void executar_candidato(Grafo **grafo, EstruturaGrafo estrutura)
{
    RelatorioCandidatoFibra relatorio;

    (void)estrutura;
    (void)candidato_fibra_construir(*grafo, candidato_fibra_parametros_padrao(),
        &relatorio);
}

/* O CSV de medicao abre o arquivo pelo utf8_fopen. */
static void executar_medicao_em_csv(Grafo **grafo, EstruturaGrafo estrutura)
{
    RegistroMedicao registro;

    (void)estrutura;
    if (medicao_preencher_do_grafo(&registro, "kruskal", *grafo, 0U)) {
        registro.tempo_ms = 1.5;
        registro.tem_custo_agm = 1;
        registro.custo_agm_km = 2.0;
        (void)medicao_gravar_csv(ARQUIVO_MEDICAO, &registro);
    }
}

/* --- Verificacao --------------------------------------------------------- */

/* Uma rodada completa. Retorna quantas alocacoes a execucao tentou. */
static size_t uma_rodada(const Cenario *cenario, EstruturaGrafo estrutura,
    size_t falha)
{
    Grafo *grafo = NULL;
    size_t inicio, usadas;

    if (cenario->preparar != NULL) grafo = cenario->preparar(estrutura);
    inicio = memoria_total();
    memoria_falhar_na(falha);
    cenario->executar(&grafo, estrutura);
    memoria_falhar_na(0U);
    usadas = memoria_total() - inicio;
    if (grafo != NULL) grafo_destruir(grafo);
    return usadas;
}

static size_t verificar(const Cenario *cenario, EstruturaGrafo estrutura)
{
    size_t total, n;

    cenario_atual = cenario->nome;
    estrutura_atual = estrutura;
    falha_atual = 0U;

    (void)uma_rodada(cenario, estrutura, 0U); /* aquecimento */
    memoria_reiniciar();
    total = uma_rodada(cenario, estrutura, 0U);
    if (memoria_vivas() != 0L) reportar("vazamento sem nenhuma falha simulada");
    if (total == 0U && !cenario->pode_nao_alocar)
        reportar("o cenario nao fez nenhuma alocacao");

    for (n = 1U; n <= total; ++n) {
        memoria_reiniciar();
        falha_atual = n;
        (void)uma_rodada(cenario, estrutura, n);
        if (memoria_vivas() != 0L)
            reportar("vazamento depois de uma falha de alocacao simulada");
    }
    falha_atual = 0U;
    return total;
}

/* O contador so vale se o ligador trocou malloc e free pelos do modulo. */
static void verificar_contador_ativo(void)
{
    void *volatile bloco;

    memoria_reiniciar();
    bloco = malloc(16U);
    if (bloco == NULL || memoria_vivas() != 1L) {
        fputs("O contador de alocacoes nao esta ativo: ligue o teste com "
              "-Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc "
              "-Wl,--wrap=free.\n", stderr);
        exit(1);
    }
    free(bloco);
    if (memoria_vivas() != 0L) {
        fputs("O contador nao acompanhou o free.\n", stderr);
        exit(1);
    }
    memoria_falhar_na(1U);
    bloco = malloc(16U);
    memoria_falhar_na(0U);
    if (bloco != NULL) {
        fputs("A falha simulada de alocacao nao funcionou.\n", stderr);
        exit(1);
    }
}

/* A busca exata precisa mesmo parar pelo limite de tempo neste grafo, senao o
 * cenario de interrupcao nao estaria cobrindo esse caminho. */
static void verificar_interrupcao_da_exata(EstruturaGrafo estrutura)
{
    Grafo *grafo = preparar_aleatorio_denso(estrutura);
    LimitesColoracaoExata limites = {0U, 1e-9};
    ResultadoColoracao resultado;
    InfoColoracaoExata info;

    cenario_atual = "coloracao_exata_limite_tempo (status)";
    estrutura_atual = estrutura;
    falha_atual = 0U;
    if (coloracao_exata(grafo, &limites, &resultado, &info) !=
        COLORACAO_EXATA_LIMITE_TEMPO)
        reportar("a busca deveria parar pelo limite de tempo");
    if (resultado.cores != NULL)
        reportar("o resultado deve ficar vazio quando a busca e interrompida");
    if (info.nos_visitados < 4096U || info.limite_inferior < 1U)
        reportar("a info da busca interrompida esta incompleta");
    grafo_destruir(grafo);
}

static void remover_arquivos(void)
{
    remove(ARQUIVO_MEDICAO);
}

static void verificar_medicao_conjunta_recusada(void)
{
    Grafo *grafo;
    RegistroMedicao registro = {0};
    int resultado;

    cenario_atual = "medicao_em_csv";
    estrutura_atual = GRAFO_ESTRUTURA_CONJUNTA;
    falha_atual = 0U;

    grafo = preparar_duas_arvores(GRAFO_ESTRUTURA_CONJUNTA);
    resultado = medicao_preencher_do_grafo(
        &registro, "kruskal", grafo, 0U);

    grafo_destruir(grafo);

    if (resultado != 0)
        reportar("a medicao deveria recusar a estrutura conjunta");

    if (memoria_vivas() != 0L)
        reportar("vazamento ao recusar a estrutura conjunta");
}

int main(void)
{
    static const Cenario cenarios[] = {
        {"construcao_com_pesos", NULL, executar_construcao, 0},
        {"kruskal_e_union_find", preparar_duas_arvores, executar_kruskal, 0},
        {"coloracao_gulosa_e_canais", preparar_aleatorio_medio,
            executar_coloracoes, 0},
        {"coloracao_exata", preparar_aleatorio_pequeno, executar_exata, 0},
        {"coloracao_exata_limite_tempo", preparar_aleatorio_denso,
            executar_exata_interrompida, 0},
        {"interferencia", preparar_antenas_sem_arestas, executar_interferencia,
            0},
        {"candidato_fibra", preparar_antenas_sem_arestas, executar_candidato,
            0},
        {"medicao_em_csv", preparar_duas_arvores, executar_medicao_em_csv, 1}
    };
    static const EstruturaGrafo estruturas[3] = {
        GRAFO_LISTA_ADJACENCIA, GRAFO_MATRIZ_ADJACENCIA,
        GRAFO_ESTRUTURA_CONJUNTA
    };
    size_t i, j;

    verificar_contador_ativo();
    remover_arquivos();
    for (j = 0U; j < 3U; ++j) verificar_interrupcao_da_exata(estruturas[j]);
    for (i = 0U; i < sizeof(cenarios) / sizeof(cenarios[0]); ++i)
        for (j = 0U; j < 3U; ++j) {
            if (cenarios[i].executar == executar_medicao_em_csv &&
                estruturas[j] == GRAFO_ESTRUTURA_CONJUNTA) {
                verificar_medicao_conjunta_recusada();
                puts("medicao_em_csv conjunta recusada conforme esperado");
            } else {
                size_t total = verificar(&cenarios[i], estruturas[j]);
                printf("%-30s %-8s %5zu alocacoes, sem vazamentos\n",
                    cenarios[i].nome, nome_estrutura(estruturas[j]), total);
            }
        }
    remover_arquivos();
    puts("Testes de vazamento da Fase II passaram.");
    return 0;
}