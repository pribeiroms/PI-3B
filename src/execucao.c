#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "execucao.h"
#include "utf8io.h"

static int ler_limite(const char *texto, size_t *limite)
{
    const char *p;
    char *fim;
    uintmax_t valor;
    if (*texto == '\0') return 0;
    for (p = texto; *p != '\0'; ++p)
        if (*p < '0' || *p > '9') return 0;
    errno = 0;
    valor = strtoumax(texto, &fim, 10);
    if (errno == ERANGE || *fim != '\0' || valor > SIZE_MAX) return 0;
    *limite = (size_t)valor;
    return 1;
}

static int ler_raio_km(const char *texto, double *raio)
{
    char *fim;
    double valor;
    if (*texto == '\0') return 0;
    errno = 0;
    valor = strtod(texto, &fim);
    if (errno == ERANGE || *fim != '\0' || !isfinite(valor) || valor <= 0.0)
        return 0;
    *raio = valor;
    return 1;
}

void execucao_exibir_ajuda(void)
{
    puts("Uso: grafo.exe [dataset.csv [limite]]\n"
         " ou: grafo.exe [--dataset arquivo] [--limite N] "
         "[--estrutura lista|matriz|conjunta] [--saida arquivo.csv] "
         "[--dot arquivo.dot] [--dot-mapa arquivo.dot] "
         "[--modo fase1|candidato|interferencia|agm|coloracao_gulosa|"
         "coloracao_welsh_powell|coloracao_exata] [--k N] [--raio-km X]\n"
         "Padroes: dataset versionado, limite 1000, saida results/execucoes.csv.\n"

         "--dot grava o mapa da area completa em coordenadas reais.\n"
         "--dot-mapa grava a serie de recortes com zoom: a regiao de maior\n"
         "concentracao e os quatro quadrantes dela.\n"

         "--modo candidato constroi o grafo candidato de cabeamento da Fase II\n"
         "e relata vertices, arestas, componentes conexos e fibra total, sem\n"
         "gravar no CSV de resultados. --k e --raio-km calibram o criterio\n"
         "nos modos candidato e agm; os padroes sao k = 6 e raio de 50 km.\n"

         "--modo interferencia constroi o grafo de interferencia entre torres\n"
         "da Fase II e relata vertices, arestas e grau maximo. Duas torres sao\n"
         "vizinhas quando sao da mesma operadora e a distancia entre elas nao\n"
         "passa da soma dos alcances. Nao tem parametros: o criterio sai do\n"
         "proprio dataset.\n"

         "--modo agm calcula a floresta geradora minima por Kruskal sobre o\n"
         "grafo candidato e relata a fibra minima e os cruzamentos.\n"

         "--modo coloracao_gulosa, coloracao_welsh_powell ou coloracao_exata\n"
         "colore o grafo de interferencia (canais de radio). Como o agm, estes\n"
         "modos medem o algoritmo e acrescentam uma linha a\n"
         "results/fase2_medicoes.csv (ou ao arquivo de --saida). Usam lista ou\n"
         "matriz (padrao lista; conjunta e recusada) e nao aceitam --dot.\n"
         "A coloracao exata para depois de 60 s e registra o limite no CSV.\n"

        "--exportar prefixo grava CSVs para figuras nos modos agm e\n"
         "coloracao_*: <prefixo>_vertices.csv (coordenadas e, na coloracao,\n"
         "cor e canal) e, no agm, <prefixo>_arestas.csv (peso em km).\n"

         "Limite 0 carrega todos os registros validos; N limita os vertices.\n"
         "A estrutura selecionada e alocada para a execucao.\n"
         "Nao misture argumentos posicionais com opcoes nomeadas.\n"
         "--help ou --ajuda exibe esta mensagem.");
}

static int modo_de_coloracao(ModoExecucao modo)
{
    return modo == EXECUCAO_MODO_COLORACAO_GULOSA ||
           modo == EXECUCAO_MODO_COLORACAO_WELSH_POWELL ||
           modo == EXECUCAO_MODO_COLORACAO_EXATA;
}

int execucao_ler_opcoes(int argc, char *argv[], OpcoesExecucao *opcoes)
{
    int i;
    unsigned int vistos = 0U;
    opcoes->dataset = "data/opencellid_brasil_filtrado.csv";
    opcoes->limite = 1000U;
    opcoes->saida = "results/execucoes.csv";
    opcoes->dot = NULL;
    opcoes->dot_mapa = NULL;
    opcoes->exportar = NULL;
    opcoes->estrutura = GRAFO_ESTRUTURA_CONJUNTA;
    opcoes->modo = EXECUCAO_MODO_FASE1;
    opcoes->candidato = candidato_fibra_parametros_padrao();
    if (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
                      strcmp(argv[1], "--ajuda") == 0)) return 0;
    if (argc > 1 && argv[1][0] != '-') {
        if (argc > 3 || argv[1][0] == '\0' ||
            (argc == 3 && !ler_limite(argv[2], &opcoes->limite))) goto invalido;
        opcoes->dataset = argv[1];
        return 1;
    }
    for (i = 1; i < argc; i += 2) {
        unsigned int opcao;
        const char *valor;
        if (i + 1 >= argc) goto invalido;
        valor = argv[i + 1];
        if (*valor == '\0') goto invalido;
        if (strcmp(argv[i], "--dataset") == 0) {
            opcao = 1U;
            opcoes->dataset = valor;
        } else if (strcmp(argv[i], "--limite") == 0) {
            opcao = 2U;
            if (!ler_limite(valor, &opcoes->limite)) goto invalido;
        } else if (strcmp(argv[i], "--saida") == 0) {
            opcao = 4U;
            opcoes->saida = valor;
        } else if (strcmp(argv[i], "--dot") == 0) {
            opcao = 16U;
            opcoes->dot = valor;
        } else if (strcmp(argv[i], "--dot-mapa") == 0) {
            opcao = 64U;
            opcoes->dot_mapa = valor;
        } else if (strcmp(argv[i], "--exportar") == 0) {
            opcao = 512U;
            opcoes->exportar = valor;
        } else if (strcmp(argv[i], "--estrutura") == 0) {
            opcao = 8U;
            if (strcmp(valor, "lista") == 0)
                opcoes->estrutura = GRAFO_LISTA_ADJACENCIA;
            else if (strcmp(valor, "matriz") == 0)
                opcoes->estrutura = GRAFO_MATRIZ_ADJACENCIA;
            else if (strcmp(valor, "conjunta") == 0)
                opcoes->estrutura = GRAFO_ESTRUTURA_CONJUNTA;
            else goto invalido;
        } else if (strcmp(argv[i], "--modo") == 0) {
            opcao = 32U;
            if (strcmp(valor, "fase1") == 0)
                opcoes->modo = EXECUCAO_MODO_FASE1;
            else if (strcmp(valor, "candidato") == 0)
                opcoes->modo = EXECUCAO_MODO_CANDIDATO;
            else if (strcmp(valor, "interferencia") == 0)
                opcoes->modo = EXECUCAO_MODO_INTERFERENCIA;
            else if (strcmp(valor, "agm") == 0)
                opcoes->modo = EXECUCAO_MODO_AGM;
            else if (strcmp(valor, "coloracao_gulosa") == 0)
                opcoes->modo = EXECUCAO_MODO_COLORACAO_GULOSA;
            else if (strcmp(valor, "coloracao_welsh_powell") == 0)
                opcoes->modo = EXECUCAO_MODO_COLORACAO_WELSH_POWELL;
            else if (strcmp(valor, "coloracao_exata") == 0)
                opcoes->modo = EXECUCAO_MODO_COLORACAO_EXATA;
            else goto invalido;
        } else if (strcmp(argv[i], "--k") == 0) {
            opcao = 128U;
            if (!ler_limite(valor, &opcoes->candidato.k) ||
                opcoes->candidato.k == 0U) goto invalido;
        } else if (strcmp(argv[i], "--raio-km") == 0) {
            opcao = 256U;
            if (!ler_raio_km(valor, &opcoes->candidato.raio_maximo_km))
                goto invalido;
        } else goto invalido;
        if ((vistos & opcao) != 0U) goto invalido;
        vistos |= opcao;
    }
    /* k e raio so fazem sentido nos modos de cabeamento. */
    if ((vistos & (128U | 256U)) != 0U &&
        opcoes->modo != EXECUCAO_MODO_CANDIDATO &&
        opcoes->modo != EXECUCAO_MODO_AGM) goto invalido;
    if (opcoes->modo == EXECUCAO_MODO_AGM || modo_de_coloracao(opcoes->modo)) {
        /* Estes modos gravam uma linha de medicao, e medicao.h so aceita lista
         * ou matriz: a conjunta mantem as duas e nao serve para comparar
         * memoria. O CSV da Fase II tem outro cabecalho que o da Fase I, por
         * isso a saida padrao tambem muda. */
        if ((vistos & 8U) == 0U) opcoes->estrutura = GRAFO_LISTA_ADJACENCIA;
        else if (opcoes->estrutura == GRAFO_ESTRUTURA_CONJUNTA) goto invalido;
        if ((vistos & 4U) == 0U) opcoes->saida = "results/fase2_medicoes.csv";
    }
    /* A exportacao de mapas da coloracao ainda nao existe (issue #89); aceitar
     * --dot aqui em silencio esconderia um engano de quem chamou. */
    if (modo_de_coloracao(opcoes->modo) && (vistos & (16U | 64U)) != 0U)
        goto invalido;
    if ((vistos & 512U) != 0U && opcoes->modo != EXECUCAO_MODO_AGM &&
        !modo_de_coloracao(opcoes->modo)) goto invalido;
    return 1;
invalido:
    fputs("Argumentos invalidos. Consulte --help. Limite deve ser inteiro nao "
          "negativo. --k (inteiro maior que zero) e --raio-km (numero maior "
          "que zero) exigem --modo candidato ou agm. Os modos agm e coloracao_* "
          "exigem --estrutura lista ou matriz, e os de coloracao nao aceitam "
          "--dot nem --dot-mapa. --exportar exige --modo agm ou coloracao_*.\n", stderr);
    return -1;
}

static void escrever_campo(FILE *arquivo, const char *texto)
{
    fputc('"', arquivo);
    for (; *texto != '\0'; ++texto) {
        if (*texto == '"') fputc('"', arquivo);
        fputc(*texto, arquivo);
    }
    fputc('"', arquivo);
}

static const char *nome_euler(ResultadoEuler euler)
{
    switch (euler) {
        case EULER_NAO_PLANAR: return "nao_planar";
        case EULER_INCONCLUSIVO: return "inconclusivo";
        default: return "nao_aplicavel";
    }
}

static const char *nome_estrutura(EstruturaGrafo estrutura)
{
    switch (estrutura) {
        case GRAFO_LISTA_ADJACENCIA: return "lista";
        case GRAFO_MATRIZ_ADJACENCIA: return "matriz";
        default: return "conjunta";
    }
}

int execucao_salvar(const OpcoesExecucao *opcoes, const ResultadoExecucao *r)
{
    const char *cabecalho = "data_utc,dataset,limite,estrutura,vertices,arestas,"
        "registros_invalidos,euler,possui_cruzamentos,quantidade_cruzamentos,"
        "status_cruzamentos,memoria_comum_bytes,memoria_lista_total_bytes,"
        "memoria_matriz_total_bytes,status_memoria,leitura_cpu_ms,"
        "construcao_cpu_ms,euler_cpu_ms,cruzamentos_cpu_ms,total_cpu_ms,status_analise\n";
    char linha[1024];
    char data[32] = "indisponivel";
    time_t agora = time(NULL);
    struct tm *utc = gmtime(&agora);
    FILE *arquivo = utf8_fopen(opcoes->saida, "a+");
    int vazio, ok;
    if (arquivo == NULL) return 0;
    rewind(arquivo);
    vazio = fgets(linha, sizeof(linha), arquivo) == NULL;
    if (ferror(arquivo) || (!vazio && strcmp(linha, cabecalho) != 0)) {
        fclose(arquivo);
        return 0;
    }
    if (fseek(arquivo, 0, SEEK_END) != 0) {
        fclose(arquivo);
        return 0;
    }
    if (utc != NULL) (void)strftime(data, sizeof(data), "%Y-%m-%dT%H:%M:%SZ", utc);
    if (vazio) fputs(cabecalho, arquivo);
    escrever_campo(arquivo, data);
    fputc(',', arquivo);
    escrever_campo(arquivo, opcoes->dataset);
    fprintf(arquivo, ",%zu,%s,%zu,%zu,%zu,%s,%d,%zu,calculado,",
        opcoes->limite, nome_estrutura(opcoes->estrutura), r->vertices, r->arestas,
        r->carregamento.registros_invalidos, nome_euler(r->euler),
        r->possui_cruzamentos, r->quantidade_cruzamentos);
    if (r->memoria_disponivel) {
        fprintf(arquivo, "%zu,%zu,%zu,estimada_modelo_alocacoes,",
            r->memoria.memoria_comum_bytes, r->memoria.memoria_lista_total_bytes,
            r->memoria.memoria_matriz_total_bytes);
    } else {
        fputs(",,,indisponivel,", arquivo);
    }
    fprintf(arquivo, "%.3f,%.3f,%.3f,%.3f,%.3f,parcial\n", r->leitura_ms,
        r->construcao_ms, r->euler_ms, r->cruzamentos_ms, r->total_cpu_ms);
    ok = !ferror(arquivo);
    if (fclose(arquivo) != 0) ok = 0;
    return ok;
}
