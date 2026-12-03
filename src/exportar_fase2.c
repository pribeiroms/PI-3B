#include <stdio.h>
#include <string.h>

#include "exportar_fase2.h"
#include "utf8io.h"

#define TAMANHO_CAMINHO 1024

/* Monta "prefixo_sufixo.csv". Retorna 0 se o resultado nao couber. */
static int montar_caminho(char *destino, size_t tamanho, const char *prefixo,
    const char *sufixo)
{
    int escritos = snprintf(destino, tamanho, "%s_%s.csv", prefixo, sufixo);
    return escritos > 0 && (size_t)escritos < tamanho;
}

void exportar_fase2_remover(const char *prefixo)
{
    static const char *sufixos[] = {"vertices", "arestas"};
    char caminho[1024];
    size_t i;

    if (prefixo == NULL) return;
    for (i = 0U; i < sizeof(sufixos) / sizeof(sufixos[0]); ++i)
        if (montar_caminho(caminho, sizeof(caminho), prefixo, sufixos[i]))
            (void)utf8_remove(caminho);
}

/* cores == NULL grava so as colunas de identificacao e posicao. */
static int gravar_vertices(const Grafo *grafo, const size_t *cores,
    const char *caminho)
{
    size_t total = grafo_quantidade_vertices(grafo);
    size_t i;
    int ok = 1;
    FILE *arquivo = utf8_fopen(caminho, "w");

    if (arquivo == NULL) return 0;
    fputs("indice,latitude,longitude,cell,mcc,net,area", arquivo);
    fputs(cores != NULL ? ",cor,canal\n" : "\n", arquivo);
    for (i = 0U; i < total; ++i) {
        Vertice vertice;
        if (!grafo_obter_vertice(grafo, i, &vertice)) {
            ok = 0;
            break;
        }
        fprintf(arquivo, "%zu,%.6f,%.6f,%llu,%u,%u,%u", i,
            vertice.coordenadas.latitude, vertice.coordenadas.longitude,
            vertice.cell, vertice.mcc, vertice.net, vertice.area);
        if (cores != NULL)
            fprintf(arquivo, ",%zu,%zu", cores[i], cores[i] + 1U);
        fputc('\n', arquivo);
    }
    if (ferror(arquivo)) ok = 0;
    if (fclose(arquivo) != 0) ok = 0;
    return ok;
}

static int gravar_arestas(const Grafo *grafo, const char *caminho)
{
    size_t total = grafo_quantidade_arestas(grafo);
    size_t i;
    int ok = 1;
    FILE *arquivo = utf8_fopen(caminho, "w");

    if (arquivo == NULL) return 0;
    fputs("indice,origem,destino,peso_km,lat_origem,lon_origem,lat_destino,"
          "lon_destino\n", arquivo);
    for (i = 0U; i < total; ++i) {
        size_t origem, destino;
        double peso;
        Vertice a, b;
        if (!grafo_obter_aresta_ponderada(grafo, i, &origem, &destino, &peso) ||
            !grafo_obter_vertice(grafo, origem, &a) ||
            !grafo_obter_vertice(grafo, destino, &b)) {
            ok = 0;
            break;
        }
        fprintf(arquivo, "%zu,%zu,%zu,%.6f,%.6f,%.6f,%.6f,%.6f\n", i, origem,
            destino, peso, a.coordenadas.latitude, a.coordenadas.longitude,
            b.coordenadas.latitude, b.coordenadas.longitude);
    }
    if (ferror(arquivo)) ok = 0;
    if (fclose(arquivo) != 0) ok = 0;
    return ok;
}

int exportar_fase2_agm(const Grafo *floresta, const char *prefixo)
{
    char caminho[TAMANHO_CAMINHO];

    if (floresta == NULL || prefixo == NULL) return 0;
    if (!montar_caminho(caminho, sizeof(caminho), prefixo, "vertices") ||
        !gravar_vertices(floresta, NULL, caminho)) return 0;
    if (!montar_caminho(caminho, sizeof(caminho), prefixo, "arestas")) return 0;
    return gravar_arestas(floresta, caminho);
}

int exportar_fase2_coloracao(const Grafo *grafo, const size_t *cores,
    const char *prefixo)
{
    char caminho[TAMANHO_CAMINHO];

    if (grafo == NULL || cores == NULL || prefixo == NULL) return 0;
    if (!montar_caminho(caminho, sizeof(caminho), prefixo, "vertices"))
        return 0;
    return gravar_vertices(grafo, cores, caminho);
}