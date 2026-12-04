#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "exportar_fase2.h"
#include "grafo.h"

#define PREFIXO "build/teste_exportar_fase2"
#define PREFIXO_COR "build/teste_exportar_fase2_cor"
#define MAX_LINHAS 16
#define TAM_LINHA 256
#define ANTENAS 4U

/* Quatro antenas colineares (latitude 0, longitude i * 0.001), mesma operadora.
 * A celula do indice 0 tem 36 bits, como as do 5G NR: o CSV nao pode truncar. */
static Grafo *criar_antenas(void)
{
    Grafo *grafo = grafo_criar_com_estrutura(GRAFO_LISTA_ADJACENCIA);
    size_t i;

    assert(grafo != NULL);
    for (i = 0U; i < ANTENAS; ++i)
        assert(grafo_adicionar_antena(grafo, 724U, 2U, 10U,
            (1ULL << 35) + i, 0.0, (double)i * 0.001, 1000.0) == (int)i);
    return grafo;
}

/* Floresta de teste: o caminho 0-1-2-3, com o peso igual a distancia. */
static void ligar_em_caminho(Grafo *grafo)
{
    size_t i;

    for (i = 0U; i + 1U < ANTENAS; ++i) {
        Vertice a, b;
        assert(grafo_obter_vertice(grafo, i, &a));
        assert(grafo_obter_vertice(grafo, i + 1U, &b));
        assert(grafo_adicionar_aresta_ponderada(grafo, i, i + 1U,
            grafo_distancia_km(a.coordenadas, b.coordenadas)));
    }
}

static size_t ler_linhas(const char *caminho, char linhas[][TAM_LINHA],
    size_t maximo)
{
    FILE *arquivo = fopen(caminho, "r");
    size_t quantidade = 0U;

    assert(arquivo != NULL);
    while (quantidade < maximo &&
           fgets(linhas[quantidade], TAM_LINHA, arquivo) != NULL) {
        linhas[quantidade][strcspn(linhas[quantidade], "\r\n")] = '\0';
        ++quantidade;
    }
    fclose(arquivo);
    return quantidade;
}

static void remover_arquivos(void)
{
    remove(PREFIXO "_vertices.csv");
    remove(PREFIXO "_arestas.csv");
    remove(PREFIXO_COR "_vertices.csv");
    remove(PREFIXO_COR "_arestas.csv");
}

static void teste_agm_grava_vertices_e_arestas(void)
{
    Grafo *grafo = criar_antenas();
    char linhas[MAX_LINHAS][TAM_LINHA];
    size_t i;

    ligar_em_caminho(grafo);
    assert(exportar_fase2_agm(grafo, PREFIXO));

    assert(ler_linhas(PREFIXO "_vertices.csv", linhas, MAX_LINHAS) == 5U);
    assert(strcmp(linhas[0],
        "indice,latitude,longitude,cell,mcc,net,area") == 0);
    assert(strcmp(linhas[1],
        "0,0.000000,0.000000,34359738368,724,2,10") == 0);
    assert(strcmp(linhas[4],
        "3,0.000000,0.003000,34359738371,724,2,10") == 0);

    assert(ler_linhas(PREFIXO "_arestas.csv", linhas, MAX_LINHAS) == 4U);
    assert(strcmp(linhas[0], "indice,origem,destino,peso_km,lat_origem,"
        "lon_origem,lat_destino,lon_destino") == 0);
    for (i = 0U; i + 1U < ANTENAS; ++i) {
        double v[8];
        CoordenadaGeografica a = {0.0, (double)i * 0.001};
        CoordenadaGeografica b = {0.0, (double)(i + 1U) * 0.001};

        assert(sscanf(linhas[i + 1U], "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf",
            &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]) == 8);
        assert(v[0] == (double)i);
        assert(v[1] == (double)i);
        assert(v[2] == (double)(i + 1U));
        assert(fabs(v[3] - grafo_distancia_km(a, b)) < 1e-6);
        assert(fabs(v[4]) < 1e-9 && fabs(v[6]) < 1e-9);
        assert(fabs(v[5] - a.longitude) < 1e-6);
        assert(fabs(v[7] - b.longitude) < 1e-6);
    }
    grafo_destruir(grafo);
}

static void teste_coloracao_grava_cor_e_canal(void)
{
    Grafo *grafo = criar_antenas();
    size_t cores[ANTENAS] = {0U, 1U, 2U, 0U};
    char linhas[MAX_LINHAS][TAM_LINHA];

    assert(exportar_fase2_coloracao(grafo, cores, PREFIXO_COR));
    assert(ler_linhas(PREFIXO_COR "_vertices.csv", linhas, MAX_LINHAS) == 5U);
    assert(strcmp(linhas[0],
        "indice,latitude,longitude,cell,mcc,net,area,cor,canal") == 0);
    assert(strcmp(linhas[1],
        "0,0.000000,0.000000,34359738368,724,2,10,0,1") == 0);
    assert(strcmp(linhas[3],
        "2,0.000000,0.002000,34359738370,724,2,10,2,3") == 0);
    assert(strcmp(linhas[4],
        "3,0.000000,0.003000,34359738371,724,2,10,0,1") == 0);
    /* A coloracao nao grava arestas. */
    assert(fopen(PREFIXO_COR "_arestas.csv", "r") == NULL);
    grafo_destruir(grafo);
}

static void teste_entradas_invalidas(void)
{
    Grafo *grafo = criar_antenas();
    size_t cores[ANTENAS] = {0U, 1U, 2U, 0U};
    char longo[2000];

    memset(longo, 'a', sizeof(longo) - 1U);
    longo[sizeof(longo) - 1U] = '\0';

    assert(!exportar_fase2_agm(NULL, PREFIXO));
    assert(!exportar_fase2_agm(grafo, NULL));
    assert(!exportar_fase2_coloracao(NULL, cores, PREFIXO));
    assert(!exportar_fase2_coloracao(grafo, NULL, PREFIXO));
    assert(!exportar_fase2_coloracao(grafo, cores, NULL));
    /* Prefixo que nao cabe no caminho e diretorio que nao existe. */
    assert(!exportar_fase2_agm(grafo, longo));
    assert(!exportar_fase2_coloracao(grafo, cores, longo));
    assert(!exportar_fase2_agm(grafo, "build/pasta_que_nao_existe/saida"));
    grafo_destruir(grafo);
}

int main(void)
{
    remover_arquivos();
    teste_agm_grava_vertices_e_arestas();
    teste_coloracao_grava_cor_e_canal();
    teste_entradas_invalidas();
    remover_arquivos();
    puts("Testes da exportacao CSV da Fase II passaram.");
    return 0;
}
