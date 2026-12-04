#include <stdio.h>
#include <string.h>

#include "algoritmos_fase2.h"
#include "coloracao.h"
#include "exportar_fase2.h"
#include "interferencia.h"
#include "medicao.h"

/* A busca exata e exponencial no pior caso; sem limite, um grafo grande
 * prenderia o programa. O CSV registra o estouro no status. */
#define LIMITE_TEMPO_EXATA_S 60.0

const char *fase2_nome_algoritmo(ModoExecucao modo)
{
    switch (modo) {
        case EXECUCAO_MODO_AGM: return "kruskal";
        case EXECUCAO_MODO_COLORACAO_GULOSA: return "coloracao_gulosa";
        case EXECUCAO_MODO_COLORACAO_WELSH_POWELL: return "coloracao_welsh_powell";
        case EXECUCAO_MODO_COLORACAO_EXATA: return "coloracao_exata";
        case EXECUCAO_MODO_FASE1:
        case EXECUCAO_MODO_CANDIDATO:
        case EXECUCAO_MODO_INTERFERENCIA: break;
    }
    return NULL;
}

static const char *nome_estrutura(EstruturaGrafo estrutura)
{
    return estrutura == GRAFO_MATRIZ_ADJACENCIA ? "matriz de adjacencia" :
        "lista de adjacencia";
}

/* Pico de memoria que o algoritmo de coloracao aloca por conta propria. Nao
 * inclui o grafo de entrada, que fica em memoria_grafo_bytes, e nao inclui a
 * pilha da recursao da exata. Inclui o vetor de resultado, porque ele tambem
 * e alocado durante a execucao.
 *
 *   Gulosa        cores + marca + sequencia                         = 3V
 *   Welsh-Powell  os tres acima mais graus e pares, que convivem com
 *                 eles porque a ordenacao roda depois das alocacoes  = 6V
 *   Exata         um unico vetor, devolvido ao chamador              = 1V
 *
 * pares e um vetor de VerticeGrau, que tem dois size_t, por isso conta como 2V.
 */
static size_t auxiliar_coloracao(ModoExecucao modo, size_t vertices)
{
    size_t fator = 3U;
    if (modo == EXECUCAO_MODO_COLORACAO_WELSH_POWELL) fator = 6U;
    else if (modo == EXECUCAO_MODO_COLORACAO_EXATA) fator = 1U;
    return fator * vertices * sizeof(size_t);
}

static StatusMedicao status_da_exata(StatusColoracaoExata status)
{
    switch (status) {
        case COLORACAO_EXATA_OK: return MEDICAO_STATUS_OK;
        case COLORACAO_EXATA_LIMITE_TAMANHO: return MEDICAO_STATUS_LIMITE_TAMANHO;
        case COLORACAO_EXATA_LIMITE_TEMPO: return MEDICAO_STATUS_LIMITE_TEMPO;
        case COLORACAO_EXATA_ERRO: break;
    }
    return MEDICAO_STATUS_ERRO;
}

int fase2_executar_coloracao(Grafo *grafo, const OpcoesExecucao *opcoes,
    double leitura_ms)
{
    const char *nome = fase2_nome_algoritmo(opcoes->modo);
    RelatorioInterferencia interferencia;
    ResultadoColoracao coloracao;
    ValidacaoColoracao validacao;
    LimitesColoracaoExata limites;
    InfoColoracaoExata info;
    StatusColoracaoExata status_exata = COLORACAO_EXATA_OK;
    RegistroMedicao registro;
    Cronometro cronometro;
    double tempo_ms;
    int concluiu, preenchida, codigo = 0;
    int exata = opcoes->modo == EXECUCAO_MODO_COLORACAO_EXATA;

    memset(&coloracao, 0, sizeof(coloracao));
    memset(&info, 0, sizeof(info));
    limites.max_vertices = 0U;
    limites.max_segundos = LIMITE_TEMPO_EXATA_S;

    if (nome == NULL || !interferencia_construir(grafo, &interferencia)) {
        fputs("Erro ao construir o grafo de interferencia. Verifique a "
              "memoria disponivel.\n", stderr);
        grafo_destruir(grafo);
        return 1;
    }
    if (!medicao_preencher_do_grafo(&registro, nome, grafo, opcoes->limite)) {
        fputs("Erro ao preparar a medicao: use --estrutura lista ou matriz.\n",
            stderr);
        grafo_destruir(grafo);
        return 1;
    }

    cronometro_iniciar(&cronometro);
    switch (opcoes->modo) {
        case EXECUCAO_MODO_COLORACAO_WELSH_POWELL:
            concluiu = coloracao_gulosa_ordem(grafo, COLORACAO_WELSH_POWELL,
                &coloracao);
            break;
        case EXECUCAO_MODO_COLORACAO_EXATA:
            status_exata = coloracao_exata(grafo, &limites, &coloracao, &info);
            concluiu = status_exata == COLORACAO_EXATA_OK;
            break;
        default:
            concluiu = coloracao_gulosa(grafo, &coloracao);
            break;
    }
    tempo_ms = cronometro_decorrido_ms(&cronometro);

    preenchida = concluiu;
    registro.tempo_ms = tempo_ms;
    registro.memoria_auxiliar_bytes =
        auxiliar_coloracao(opcoes->modo, interferencia.vertices);
    registro.status = exata ? status_da_exata(status_exata) :
        (concluiu ? MEDICAO_STATUS_OK : MEDICAO_STATUS_ERRO);
    if (concluiu && (!coloracao_validar(grafo, &coloracao, &validacao) ||
                     !validacao.valida)) {
        fputs("Erro: a coloracao produzida e invalida.\n", stderr);
        registro.status = MEDICAO_STATUS_ERRO;
        concluiu = 0;
    }
    if (concluiu) {
        registro.tem_numero_cores = 1;
        registro.numero_cores = coloracao.total_cores;
    }

    printf("\nColoracao de vertices (Fase II): %s\n"
        "Estrutura: %s\nVertices: %zu\nArestas de interferencia: %zu\n"
        "Grau maximo (Delta): %zu; limite superior de canais (Delta + 1): %zu\n",
        nome, nome_estrutura(grafo_estrutura(grafo)), interferencia.vertices,
        interferencia.arestas, interferencia.grau_maximo,
        interferencia.grau_maximo + 1U);
    if (concluiu)
        printf("Cores usadas (canais): %zu\nColoracao valida: sim\n",
            coloracao.total_cores);
    else if (exata)
        printf("Coloracao exata interrompida: %s\n",
            coloracao_mensagem_exata(status_exata));
    else
        fputs("A coloracao nao foi concluida.\n", stdout);
    if (exata)
        printf("Busca exata: %.3f s, limite inferior de cores: %zu, nos "
            "visitados: %llu\n", info.segundos, info.limite_inferior,
            info.nos_visitados);
    printf("Tempo do algoritmo: %.6f ms (leitura: %.3f ms)\n", tempo_ms,
        leitura_ms);

    if (!medicao_gravar_csv(opcoes->saida, &registro)) {
        fprintf(stderr, "Erro ao registrar a medicao em %s. Verifique o "
            "diretorio, as permissoes e se o arquivo possui o cabecalho "
            "esperado.\n", opcoes->saida);
        codigo = 1;
    } else {
        printf("Medicao acrescentada em: %s\n", opcoes->saida);
    }
    if (opcoes->exportar != NULL) {
        if (!concluiu) {
            /* Apaga a sobra de uma rodada anterior com o mesmo prefixo: um
             * arquivo antigo no lugar certo passa por resultado desta rodada. */
            exportar_fase2_remover(opcoes->exportar);
            fputs("Aviso: coloracao nao concluida; CSVs antigos do mesmo "
                  "prefixo foram removidos e nada foi exportado.\n", stderr);
        }
        else if (exportar_fase2_coloracao(grafo, coloracao.cores,
                     opcoes->exportar))
            printf("CSV da coloracao exportado com o prefixo: %s\n",
                opcoes->exportar);
        else {
            fprintf(stderr, "Erro ao exportar o CSV da coloracao com o "
                "prefixo %s. Verifique se o diretorio existe e as "
                "permissoes.\n", opcoes->exportar);
            codigo = 1;
        }
    }
    if (registro.status == MEDICAO_STATUS_ERRO) codigo = 1;
    if (preenchida) coloracao_liberar(&coloracao);
    grafo_destruir(grafo);
    return codigo;
}

int fase2_registrar_kruskal(const OpcoesExecucao *opcoes, const Grafo *candidato,
    const Grafo *floresta, const RelatorioAGM *relatorio, double tempo_ms)
{
    RegistroMedicao registro, saida;

    if (opcoes == NULL || relatorio == NULL ||
        !medicao_preencher_do_grafo(&registro, "kruskal", candidato,
            opcoes->limite)) return 0;
    registro.tempo_ms = tempo_ms;
    registro.tem_custo_agm = 1;
    registro.custo_agm_km = relatorio->custo_total_km;
    /* Pico do Kruskal: o Union-Find (um size_t de pai e um unsigned char de
     * rank por vertice), a copia ordenada das arestas do candidato e a
     * floresta de saida. O cabecalho do struct do Union-Find, de poucas
     * dezenas de bytes, nao entra. */
    registro.memoria_auxiliar_bytes =
        registro.vertices * (sizeof(size_t) + sizeof(unsigned char)) +
        registro.arestas * sizeof(Aresta);
    if (medicao_preencher_do_grafo(&saida, "kruskal", floresta, opcoes->limite))
        registro.memoria_auxiliar_bytes += saida.memoria_grafo_bytes;
    return medicao_gravar_csv(opcoes->saida, &registro);
}