#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "analise_planaridade.h"
#include "agm.h"
#include "candidato_fibra.h"
#include "execucao.h"
#include "exportar_dot.h"
#include "interferencia.h"
#include "algoritmos_fase2.h"
#include "medicao.h"
#include "exportar_fase2.h"

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

static double decorrido_ms(clock_t inicio, clock_t fim)
{
    if (inicio == (clock_t)-1 || fim == (clock_t)-1) return -1.0;
    return (double)(fim - inicio) * 1000.0 / CLOCKS_PER_SEC;
}

static const char *nome_estrutura(EstruturaGrafo estrutura)
{
    switch (estrutura) {
    case GRAFO_LISTA_ADJACENCIA: return "lista de adjacencia";
    case GRAFO_MATRIZ_ADJACENCIA: return "matriz de adjacencia";
    default: return "lista e matriz simultaneas (conjunta)";
    }
}

/* Modo --candidato: constroi o grafo de rotas possiveis de fibra e relata o
 * que a issue #68 pede. A quantidade de componentes conexos e o indicador de
 * calibracao de k e do raio, conforme docs/MODELAGEM_PESOS_FASE2.md.
 * Retorna o codigo de saida do programa. */
static int executar_candidato(Grafo *grafo, const OpcoesExecucao *opcoes,
                              double leitura_ms)
{
    RelatorioCandidatoFibra relatorio;
    Cruzamento *cruzamentos = NULL;
    size_t cruzamentos_quantidade = 0U;
    clock_t inicio, fim;

    inicio = clock();
    if (!candidato_fibra_construir(grafo, opcoes->candidato, &relatorio)) {
        fputs("Erro ao construir o grafo candidato de cabeamento. Verifique "
              "os parametros e a memoria disponivel.\n", stderr);
        grafo_destruir(grafo);
        return 1;
    }
    fim = clock();
    printf("\nGrafo candidato de cabeamento (Fase II)\n"
        "Criterio: k = %zu vizinhos mais proximos, raio maximo de %g km\n"
        "Vertices: %zu\nArestas: %zu\nComponentes conexos: %zu\n"
        "Antenas sem rota candidata: %zu\n"
        "Soma das rotas candidatas: %.4f km\nMaior rota candidata: %.4f km\n"
        "Tempos de CPU em ms (-1 = indisponivel):\nLeitura: %g\n"
        "Construcao: %g\n",
        opcoes->candidato.k, opcoes->candidato.raio_maximo_km,
        relatorio.vertices, relatorio.arestas, relatorio.componentes,
        relatorio.vertices_isolados, relatorio.peso_total_km,
        relatorio.maior_aresta_km, leitura_ms, decorrido_ms(inicio, fim));
    if (relatorio.componentes > 1U)
        puts("Aviso: o grafo tem mais de um componente conexo; o Kruskal "
             "produzira uma floresta geradora minima, uma arvore por "
             "componente.");
    puts("A soma acima considera todas as rotas candidatas, nao a arvore "
         "geradora minima: a metragem de fibra sai do Kruskal (#74).");
    /* Os cruzamentos do candidato so sao detectados quando ha mapa a exportar:
     * a deteccao e O(E^2) e nao entra nas medicoes de tempo acima. */
    if (opcoes->dot != NULL || opcoes->dot_mapa != NULL) {
        cruzamentos_quantidade = grafo_detectar_cruzamentos(grafo, &cruzamentos);
        printf("Cruzamentos no grafo candidato: %zu\n", cruzamentos_quantidade);
    }
    if (opcoes->dot != NULL) {
        if (exportar_dot(grafo, cruzamentos, cruzamentos_quantidade, opcoes->dot))
            printf("Mapa do grafo candidato exportado em: %s\n", opcoes->dot);
        else
            fprintf(stderr, "Erro ao exportar o grafo candidato em %s. "
                "Verifique o diretorio e as permissoes.\n", opcoes->dot);
    }
    if (opcoes->dot_mapa != NULL) {
        size_t gravados = exportar_dot_mapas(grafo, cruzamentos,
            cruzamentos_quantidade, opcoes->dot_mapa);
        if (gravados > 0U)
            printf("Recortes do grafo candidato exportados: %zu arquivo(s) a "
                "partir de %s\n", gravados, opcoes->dot_mapa);
        else
            fprintf(stderr, "Erro ao exportar os recortes do grafo candidato "
                "em %s. Verifique o diretorio e as permissoes.\n",
                opcoes->dot_mapa);
    }
    free(cruzamentos);
    grafo_destruir(grafo);
    return 0;
}

/* Modo --interferencia: constroi o grafo de interferencia entre torres e
 * relata o que a issue #69 pede -- vertices, arestas e grau maximo. O grau
 * maximo e o indicador que importa para a trilha da coloracao: a coloracao
 * gulosa usa no maximo Delta + 1 cores, logo esse valor e o limite superior de
 * canais de radio. Retorna o codigo de saida do programa. */
static int executar_interferencia(Grafo *grafo, const OpcoesExecucao *opcoes,
                                  double leitura_ms)
{
    RelatorioInterferencia relatorio;
    clock_t inicio, fim;

    inicio = clock();
    if (!interferencia_construir(grafo, &relatorio)) {
        fputs("Erro ao construir o grafo de interferencia. Verifique a "
              "memoria disponivel.\n", stderr);
        grafo_destruir(grafo);
        return 1;
    }
    fim = clock();
    printf("\nGrafo de interferencia entre torres (Fase II)\n"
        "Criterio: mesma operadora (mcc, net e area) e distancia menor ou "
        "igual a soma dos alcances\n"
        "Vertices: %zu\nArestas: %zu\n"
        "Grau maximo (Delta): %zu, na antena de indice %zu\n"
        "Limite superior de canais de radio (Delta + 1): %zu\n"
        "Antenas sem interferencia: %zu\n"
        "Tempos de CPU em ms (-1 = indisponivel):\nLeitura: %g\n"
        "Construcao: %g\n",
        relatorio.vertices, relatorio.arestas, relatorio.grau_maximo,
        relatorio.vertice_grau_maximo, relatorio.grau_maximo + 1U,
        relatorio.vertices_isolados, leitura_ms, decorrido_ms(inicio, fim));
    puts("O limite acima e o pior caso da coloracao gulosa; a quantidade de "
         "canais efetivamente usada sai da coloracao (#79).");
    /* O grafo de interferencia nao passa pelo detector de cruzamentos: as
     * arestas aqui representam sobreposicao de sinal, nao cabo enterrado, e
     * cruzar no mapa nao custa nada. Por isso o mapa sai sem destaques. */
    if (opcoes->dot != NULL) {
        if (exportar_dot(grafo, NULL, EXPORTAR_DOT_SEM_CONTAGEM, opcoes->dot))
            printf("Mapa do grafo de interferencia exportado em: %s\n",
                opcoes->dot);
        else
            fprintf(stderr, "Erro ao exportar o grafo de interferencia em %s. "
                "Verifique o diretorio e as permissoes.\n", opcoes->dot);
    }
    if (opcoes->dot_mapa != NULL) {
        size_t gravados = exportar_dot_mapas(grafo, NULL, EXPORTAR_DOT_SEM_CONTAGEM, opcoes->dot_mapa);
        if (gravados > 0U)
            printf("Recortes do grafo de interferencia exportados: %zu "
                "arquivo(s) a partir de %s\n", gravados, opcoes->dot_mapa);
        else
            fprintf(stderr, "Erro ao exportar os recortes do grafo de "
                "interferencia em %s. Verifique o diretorio e as "
                "permissoes.\n", opcoes->dot_mapa);
    }
    grafo_destruir(grafo);
    return 0;
}

/* Mede so a chamada de agm_kruskal, sem a construcao do grafo candidato. */
static int calcular_kruskal(const Grafo *grafo, Grafo **floresta,
                            RelatorioAGM *relatorio, double *tempo_ms)
{
    Cronometro cronometro;
    int ok;

    cronometro_iniciar(&cronometro);
    ok = agm_kruskal(grafo, floresta, relatorio);
    *tempo_ms = cronometro_decorrido_ms(&cronometro);
    return ok;
}

/* Executa as issues #74 e #76 sobre o grafo candidato da Fase II e registra a
 * medicao do Kruskal no CSV da Fase II (issue #88). */
static int executar_agm(Grafo *grafo, const OpcoesExecucao *opcoes,
                        double leitura_ms)
{
    RelatorioCandidatoFibra candidato;
    RelatorioAGM relatorio;
    Grafo *floresta = NULL;
    Cruzamento *cruzamentos = NULL;
    size_t cruzamentos_candidato, cruzamentos_agm;
    double kruskal_ms = -1.0;
    int codigo = 0;
    EstimativaMemoriaGrafo memoria;
    int memoria_disponivel;
    clock_t inicio = clock(), fim;

    if (!candidato_fibra_construir(grafo, opcoes->candidato, &candidato) ||
        !calcular_kruskal(grafo, &floresta, &relatorio, &kruskal_ms)) {
        fputs("Erro ao calcular a arvore geradora minima. Verifique os "
              "parametros e a memoria disponivel.\n", stderr);
        grafo_destruir(floresta);
        grafo_destruir(grafo);
        return 1;
    }
    cruzamentos_candidato = grafo_detectar_cruzamentos(grafo, NULL);
    cruzamentos_agm = grafo_detectar_cruzamentos(floresta, &cruzamentos);
    memoria_disponivel = grafo_estimar_memoria(grafo, &memoria);
    fim = clock();
    printf("\nFloresta geradora minima por Kruskal (Fase II)\n"
        "Vertices: %zu\nArestas selecionadas: %zu\nArvores geradas: %zu\n"
        "Fibra minima: %.4f km\n"
        "Cruzamentos no grafo candidato: %zu\n"
        "Cruzamentos na AGM: %zu\n",
        relatorio.vertices, relatorio.arestas, relatorio.arvores,
        relatorio.custo_total_km, cruzamentos_candidato, cruzamentos_agm);
    if (memoria_disponivel)
        printf("Memoria estimada (%s): %zu bytes (modelo de alocacoes)\n",
            opcoes->estrutura == GRAFO_LISTA_ADJACENCIA ? "lista" : "matriz",
            opcoes->estrutura == GRAFO_LISTA_ADJACENCIA ?
                memoria.memoria_lista_total_bytes : memoria.memoria_matriz_total_bytes);
    else
        puts("Memoria estimada: indisponivel");
    /* O caso sem cruzamento vem primeiro: quando a AGM zera os cruzamentos de
     * um candidato que tinha algum, as duas primeiras condicoes seriam
     * verdadeiras, e a mensagem mandaria avaliar cruzamentos que nao existem. */
    if (cruzamentos_agm == 0U)
        puts("Impacto: a AGM nao apresenta cruzamentos detectados, reduzindo a "
             "necessidade de isolamento por cruzamento.");
    else if (cruzamentos_agm < cruzamentos_candidato)
        puts("Impacto: a selecao da AGM reduz os cruzamentos; avaliar isolamento "
             "nos cruzamentos restantes.");
    else
        puts("Impacto: os cruzamentos permanecem na AGM; avaliar isolamento "
             "dos cabos nesses pontos.");
    printf("Tempo de calculo, incluindo cruzamentos: %g ms (leitura: %g ms)\n",
        decorrido_ms(inicio, fim), leitura_ms);
    printf("Tempo do Kruskal: %.6f ms\n", kruskal_ms);
    if (opcoes->dot != NULL) {
        if (exportar_dot(floresta, cruzamentos, cruzamentos_agm, opcoes->dot))
            printf("Mapa da AGM exportado em: %s\n", opcoes->dot);
        else fprintf(stderr, "Erro ao exportar o mapa da AGM em %s.\n", opcoes->dot);
    }
    if (opcoes->dot_mapa != NULL) {
        size_t gravados = exportar_dot_mapas(floresta, cruzamentos,
            cruzamentos_agm, opcoes->dot_mapa);
        if (gravados > 0U)
            printf("Recortes da AGM exportados: %zu arquivo(s).\n", gravados);
        else fprintf(stderr, "Erro ao exportar os recortes da AGM em %s.\n",
            opcoes->dot_mapa);
    }
    if (opcoes->exportar != NULL) {
        if (exportar_fase2_agm(floresta, opcoes->exportar))
            printf("CSVs da AGM exportados com o prefixo: %s\n",
                opcoes->exportar);
        else {
            fprintf(stderr, "Erro ao exportar os CSVs da AGM com o prefixo "
                "%s. Verifique se o diretorio existe e as permissoes.\n",
                opcoes->exportar);
            codigo = 1;
        }
    }
    if (!fase2_registrar_kruskal(opcoes, grafo, floresta, &relatorio, kruskal_ms)) {
        fprintf(stderr, "Erro ao registrar a medicao em %s. Verifique o "
            "diretorio, as permissoes e se o arquivo possui o cabecalho "
            "esperado.\n", opcoes->saida);
        codigo = 1;
    } else {
        printf("Medicao acrescentada em: %s\n", opcoes->saida);
    }
    free(cruzamentos);
    grafo_destruir(floresta);
    grafo_destruir(grafo);
    (void)candidato;
    return codigo;
}

static int executar(int argc, char *argv[])
{
    OpcoesExecucao opcoes;
    ResultadoExecucao resultado = {0};
    char erro[128];
    Grafo *grafo;
    size_t quantidade_cruzamentos;
    Cruzamento *cruzamentos;
    clock_t inicio, fim, inicio_total, fim_total;
    int status = execucao_ler_opcoes(argc, argv, &opcoes);
    if (status == 0) {
        execucao_exibir_ajuda();
        return 0;
    }
    if (status < 0) return 2;
    inicio_total = clock();
    grafo = grafo_criar_com_estrutura(opcoes.estrutura);
    if (grafo == NULL) {
        fputs("Erro ao criar o grafo.\n", stderr);
        return 1;
    }
    printf("Dataset: %s\nLimite de vertices: %zu (0 = todos)\n"
        "Estrutura: %s.\n", opcoes.dataset, opcoes.limite,
        nome_estrutura(opcoes.estrutura));
    inicio = clock();
    if (!dataset_carregar_opencellid(grafo, opcoes.dataset, opcoes.limite,
        &resultado.carregamento, erro, sizeof(erro))) {
        fprintf(stderr, "Erro ao carregar dataset: %s\n", erro);
        grafo_destruir(grafo);
        return 1;
    }
    fim = clock();
    resultado.leitura_ms = decorrido_ms(inicio, fim);
    if (resultado.carregamento.registros_carregados == 0U) {
        fputs("Erro ao carregar dataset: nenhum registro valido encontrado.\n", stderr);
        grafo_destruir(grafo);
        return 1;
    }
    if (opcoes.modo == EXECUCAO_MODO_CANDIDATO)
        return executar_candidato(grafo, &opcoes, resultado.leitura_ms);
    if (opcoes.modo == EXECUCAO_MODO_INTERFERENCIA)
        return executar_interferencia(grafo, &opcoes, resultado.leitura_ms);
    if (opcoes.modo == EXECUCAO_MODO_AGM)
        return executar_agm(grafo, &opcoes, resultado.leitura_ms);
    if (opcoes.modo == EXECUCAO_MODO_COLORACAO_GULOSA ||
        opcoes.modo == EXECUCAO_MODO_COLORACAO_WELSH_POWELL ||
        opcoes.modo == EXECUCAO_MODO_COLORACAO_EXATA)
        return fase2_executar_coloracao(grafo, &opcoes, resultado.leitura_ms);
    inicio = clock();
    if (!grafo_construir_conexoes_ex(grafo, &resultado.arestas)) {
        fputs("Erro ao construir conexoes do grafo (memoria insuficiente).\n", stderr);
        grafo_destruir(grafo);
        return 1;
    }
    fim = clock();
    resultado.construcao_ms = decorrido_ms(inicio, fim);
    resultado.vertices = grafo_quantidade_vertices(grafo);

    inicio = clock();
    resultado.euler = grafo_verificar_euler(grafo);
    fim = clock();
    resultado.euler_ms = decorrido_ms(inicio, fim);

    inicio = clock();
    quantidade_cruzamentos = grafo_detectar_cruzamentos(grafo, &cruzamentos);
    resultado.quantidade_cruzamentos = quantidade_cruzamentos;
    resultado.possui_cruzamentos = quantidade_cruzamentos > 0U;
    fim = clock();
    resultado.cruzamentos_ms = decorrido_ms(inicio, fim);

    resultado.memoria_disponivel = grafo_estimar_memoria(grafo, &resultado.memoria);

    printf("Registros invalidos ignorados: %zu\n"
        "Tempos de CPU em ms (-1 = indisponivel):\n"
        "Leitura: %g\nConstrucao: %g\nEuler: %g\nCruzamentos: %g\n",
        resultado.carregamento.registros_invalidos, resultado.leitura_ms,
        resultado.construcao_ms, resultado.euler_ms, resultado.cruzamentos_ms);

    if (quantidade_cruzamentos > 0U) {
        size_t i;
        puts("Detalhamento dos cruzamentos:");
        for (i = 0U; i < quantidade_cruzamentos; ++i) {
            size_t origem_a, destino_a, origem_b, destino_b;
            grafo_obter_aresta(grafo, cruzamentos[i].aresta_a, &origem_a, &destino_a);
            grafo_obter_aresta(grafo, cruzamentos[i].aresta_b, &origem_b, &destino_b);
            printf("  Aresta %zu (antenas %zu-%zu) x Aresta %zu (antenas %zu-%zu)\n",
                cruzamentos[i].aresta_a, origem_a, destino_a,
                cruzamentos[i].aresta_b, origem_b, destino_b);
        }
    }
    if (opcoes.dot != NULL) {
        if (exportar_dot(grafo, cruzamentos, quantidade_cruzamentos, opcoes.dot))
            printf("Mapa da area completa exportado em: %s\n", opcoes.dot);
        else
            fprintf(stderr, "Erro ao exportar o grafo em %s. Verifique o "
                "diretorio e as permissoes.\n", opcoes.dot);
    }
    if (opcoes.dot_mapa != NULL) {
        size_t gravados = exportar_dot_mapas(grafo, cruzamentos,
            quantidade_cruzamentos, opcoes.dot_mapa);
        if (gravados > 0U)
            printf("Recortes do mapa exportados: %zu arquivo(s) a partir "
                "de %s\n", gravados, opcoes.dot_mapa);
        else
            fprintf(stderr, "Erro ao exportar os recortes do mapa em %s. "
                "Verifique o diretorio e as permissoes.\n", opcoes.dot_mapa);
    }
    free(cruzamentos);

    grafo_destruir(grafo);
    fim_total = clock();
    resultado.total_cpu_ms = decorrido_ms(inicio_total, fim_total);
    printf("Total da execucao: %g\n", resultado.total_cpu_ms);

    if (resultado.memoria_disponivel) {
        printf("Memoria estimada em bytes (modelo das alocacoes do grafo):\n"
            "Comum: %zu\nLista de adjacencia: %zu\nMatriz de adjacencia: %zu\n",
            resultado.memoria.memoria_comum_bytes,
            resultado.memoria.memoria_lista_total_bytes,
            resultado.memoria.memoria_matriz_total_bytes);
    } else {
        puts("Estimativa de memoria: indisponivel (overflow ou entrada invalida).");
    }
        analise_planaridade_exibir(stdout, resultado.vertices, resultado.arestas,
        resultado.euler, resultado.possui_cruzamentos,
        &resultado.quantidade_cruzamentos, NULL);
    if (!execucao_salvar(&opcoes, &resultado)) {
        fprintf(stderr, "Erro ao salvar resultados em %s. Verifique o diretorio, "
            "as permissoes e se o arquivo possui o cabecalho esperado.\n", opcoes.saida);
        return 1;
    }
    printf("Resultados acrescentados em: %s\n", opcoes.saida);
    return 0;
}

#ifdef _WIN32

/* No Windows, o char *argv[] que o C entrega ja vem recodificado pela CRT
 * na code page ANSI do sistema. Para caminhos com acentos (ex.: um projeto
 * dentro de "...\Area de Trabalho\..."), essa recodificacao nao bate com o
 * UTF-16 que o PowerShell usa internamente nem com o UTF-8 que o restante
 * do programa espera -- causando falha ao abrir o dataset e divergencia
 * nos caminhos gravados no CSV de resultados.
 *
 * Para evitar isso, ignoramos o argv ja convertido e buscamos os
 * argumentos originais em UTF-16 diretamente do sistema, convertendo-os
 * para UTF-8 nos mesmos. Dessa forma o restante do programa (e o arquivo
 * CSV gravado) trabalha sempre em UTF-8, de forma consistente.
 */
int main(void)
{
    LPWSTR *wargv;
    int wargc;
    int i;
    char **argv_utf8;
    int status;

    wargv = CommandLineToArgvW(GetCommandLineW(), &wargc);
    if (wargv == NULL) {
        fputs("Erro ao obter os argumentos da linha de comando.\n", stderr);
        return 1;
    }

    argv_utf8 = (char **)malloc((size_t)wargc * sizeof(char *));
    if (argv_utf8 == NULL) {
        fputs("Erro: memoria insuficiente para converter os argumentos.\n", stderr);
        LocalFree(wargv);
        return 1;
    }

    for (i = 0; i < wargc; ++i) {
        int tamanho = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, NULL, 0,
            NULL, NULL);
        if (tamanho <= 0) {
            fputs("Erro ao converter os argumentos para UTF-8.\n", stderr);
            LocalFree(wargv);
            return 1;
        }
        argv_utf8[i] = (char *)malloc((size_t)tamanho);
        if (argv_utf8[i] == NULL) {
            fputs("Erro: memoria insuficiente para converter os argumentos.\n", stderr);
            LocalFree(wargv);
            return 1;
        }
        WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, argv_utf8[i], tamanho,
            NULL, NULL);
    }
    LocalFree(wargv);

    status = executar(wargc, argv_utf8);

    for (i = 0; i < wargc; ++i) free(argv_utf8[i]);
    free(argv_utf8);
    return status;
}

#else

int main(int argc, char *argv[])
{
    return executar(argc, argv);
}

#endif