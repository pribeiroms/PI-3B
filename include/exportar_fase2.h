#ifndef EXPORTAR_FASE2_H
#define EXPORTAR_FASE2_H

#include <stddef.h>

#include "grafo.h"

/* Exportacao em CSV dos resultados da Fase II (issue #89), para gerar as
 * figuras do artigo. O DOT da AGM continua sendo gerado por exportar_dot.h;
 * este modulo grava as tabelas que o DOT nao traz: coordenadas reais, peso em
 * km e canal de cada torre.
 *
 * "prefixo" e a base dos nomes: cada funcao grava <prefixo>_vertices.csv e,
 * quando for o caso, <prefixo>_arestas.csv. O diretorio do prefixo precisa
 * existir. Os arquivos existentes sao sobrescritos.
 *
 * Todas retornam 1 em sucesso e 0 em erro (argumento nulo, prefixo longo
 * demais, falha ao abrir, gravar ou fechar).
 */

/* Floresta geradora minima. Grava:
 *   <prefixo>_vertices.csv  indice,latitude,longitude,cell,mcc,net,area
 *   <prefixo>_arestas.csv   indice,origem,destino,peso_km,lat_origem,
 *                           lon_origem,lat_destino,lon_destino
 * Os vertices saem todos, inclusive os sem aresta na floresta. O peso e a
 * distancia geodesica, em quilometros, com 6 casas decimais.
 */
int exportar_fase2_agm(const Grafo *floresta, const char *prefixo);

/* Coloracao de vertices. Grava so <prefixo>_vertices.csv, com as colunas acima
 * mais cor e canal: cores[v] e a cor do vertice v, numerada a partir de 0, e o
 * canal e a cor + 1 (a mesma convencao de coloracao_mapear_canais). O vetor
 * cores deve ter grafo_quantidade_vertices(grafo) posicoes.
 */
int exportar_fase2_coloracao(const Grafo *grafo, const size_t *cores,
    const char *prefixo);

/* Apaga <prefixo>_vertices.csv e <prefixo>_arestas.csv, se existirem. Serve
 * para o caso em que a execucao nao produziu resultado: sem isso, os arquivos
 * da rodada anterior continuam no lugar e um script de geracao de figuras os
 * usaria como se fossem desta rodada. Nao retorna erro: arquivo inexistente e
 * o caso normal.
 */
void exportar_fase2_remover(const char *prefixo);

#endif