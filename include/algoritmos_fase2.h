#ifndef ALGORITMOS_FASE2_H
#define ALGORITMOS_FASE2_H

#include "agm.h"
#include "execucao.h"
#include "grafo.h"

/* Execucao medida dos algoritmos da Fase II (issues #87 e #88). Cada execucao
 * acrescenta uma linha ao CSV de medicao.h, em opcoes->saida.
 *
 * memoria_auxiliar_bytes, nesta etapa, e a memoria da estrutura de saida do
 * algoritmo (a floresta do Kruskal ou o vetor de cores da coloracao), pelo
 * mesmo modelo de grafo_estimar_memoria. Os buffers temporarios internos dos
 * algoritmos nao entram.
 */

/* Nome do algoritmo no CSV: "kruskal", "coloracao_gulosa",
 * "coloracao_welsh_powell" ou "coloracao_exata". NULL para os modos que nao
 * medem um algoritmo (fase1, candidato e interferencia). */
const char *fase2_nome_algoritmo(ModoExecucao modo);

/* Constroi o grafo de interferencia sobre as antenas ja carregadas, colore com
 * o algoritmo do modo, valida a coloracao, imprime o relatorio e grava a
 * medicao. Libera o grafo. Retorna o codigo de saida do programa: 0 em
 * sucesso, inclusive quando a coloracao exata para no limite (o limite fica
 * registrado no status do CSV), e 1 em erro. */
int fase2_executar_coloracao(Grafo *grafo, const OpcoesExecucao *opcoes,
    double leitura_ms);

/* Grava a medicao do Kruskal: candidato e o grafo de entrada, floresta e a
 * saida, e tempo_ms mede so a chamada de agm_kruskal. Retorna 1 em sucesso. */
int fase2_registrar_kruskal(const OpcoesExecucao *opcoes, const Grafo *candidato,
    const Grafo *floresta, const RelatorioAGM *relatorio, double tempo_ms);

#endif
