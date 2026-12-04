#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "execucao.h"

#define QUANTIDADE(vetor) ((int)(sizeof(vetor) / sizeof((vetor)[0])))

static void teste_padroes_da_fase1_preservados(void)
{
    char *argv[] = {"grafo.exe"};
    OpcoesExecucao opcoes;

    assert(execucao_ler_opcoes(QUANTIDADE(argv), argv, &opcoes) == 1);
    assert(opcoes.modo == EXECUCAO_MODO_FASE1);
    assert(opcoes.estrutura == GRAFO_ESTRUTURA_CONJUNTA);
    assert(opcoes.limite == 1000U);
    assert(strcmp(opcoes.saida, "results/execucoes.csv") == 0);
}

static void teste_modos_de_cabeamento_e_interferencia_mantem_padroes(void)
{
    char *candidato[] = {"grafo.exe", "--modo", "candidato"};
    char *interferencia[] = {"grafo.exe", "--modo", "interferencia"};
    OpcoesExecucao opcoes;

    assert(execucao_ler_opcoes(QUANTIDADE(candidato), candidato, &opcoes) == 1);
    assert(opcoes.modo == EXECUCAO_MODO_CANDIDATO);
    assert(opcoes.estrutura == GRAFO_ESTRUTURA_CONJUNTA);
    assert(strcmp(opcoes.saida, "results/execucoes.csv") == 0);
    assert(execucao_ler_opcoes(QUANTIDADE(interferencia), interferencia, &opcoes) == 1);
    assert(opcoes.modo == EXECUCAO_MODO_INTERFERENCIA);
    assert(opcoes.estrutura == GRAFO_ESTRUTURA_CONJUNTA);
}

static void teste_modos_medidos_usam_padroes_da_fase2(void)
{
    char *agm[] = {"grafo.exe", "--modo", "agm"};
    char *gulosa[] = {"grafo.exe", "--modo", "coloracao_gulosa"};
    char *welsh[] = {"grafo.exe", "--modo", "coloracao_welsh_powell"};
    char *exata[] = {"grafo.exe", "--modo", "coloracao_exata"};
    OpcoesExecucao opcoes;

    assert(execucao_ler_opcoes(QUANTIDADE(agm), agm, &opcoes) == 1);
    assert(opcoes.modo == EXECUCAO_MODO_AGM);
    assert(opcoes.estrutura == GRAFO_LISTA_ADJACENCIA);
    assert(strcmp(opcoes.saida, "results/fase2_medicoes.csv") == 0);
    assert(execucao_ler_opcoes(QUANTIDADE(gulosa), gulosa, &opcoes) == 1);
    assert(opcoes.modo == EXECUCAO_MODO_COLORACAO_GULOSA);
    assert(opcoes.estrutura == GRAFO_LISTA_ADJACENCIA);
    assert(strcmp(opcoes.saida, "results/fase2_medicoes.csv") == 0);
    assert(execucao_ler_opcoes(QUANTIDADE(welsh), welsh, &opcoes) == 1);
    assert(opcoes.modo == EXECUCAO_MODO_COLORACAO_WELSH_POWELL);
    assert(execucao_ler_opcoes(QUANTIDADE(exata), exata, &opcoes) == 1);
    assert(opcoes.modo == EXECUCAO_MODO_COLORACAO_EXATA);
}

static void teste_modo_medido_respeita_limite_estrutura_e_saida(void)
{
    char *argv[] = {"grafo.exe", "--modo", "coloracao_exata",
        "--estrutura", "matriz", "--limite", "500", "--saida", "x.csv"};
    OpcoesExecucao opcoes;

    assert(execucao_ler_opcoes(QUANTIDADE(argv), argv, &opcoes) == 1);
    assert(opcoes.modo == EXECUCAO_MODO_COLORACAO_EXATA);
    assert(opcoes.estrutura == GRAFO_MATRIZ_ADJACENCIA);
    assert(opcoes.limite == 500U);
    assert(strcmp(opcoes.saida, "x.csv") == 0);
}

static void teste_agm_aceita_k_raio_e_mapas(void)
{
    char *argv[] = {"grafo.exe", "--modo", "agm", "--k", "8", "--raio-km", "30",
        "--dot", "agm.dot", "--dot-mapa", "agm_mapa.dot"};
    OpcoesExecucao opcoes;

    assert(execucao_ler_opcoes(QUANTIDADE(argv), argv, &opcoes) == 1);
    assert(opcoes.candidato.k == 8U);
    assert(opcoes.candidato.raio_maximo_km == 30.0);
    assert(strcmp(opcoes.dot, "agm.dot") == 0);
}

/* As mensagens "Argumentos invalidos" que aparecem na saida de erro durante
 * estes casos sao esperadas: sao a resposta do programa a cada recusa. */
static void teste_recusas_dos_modos_medidos(void)
{
    char *desconhecido[] = {"grafo.exe", "--modo", "dijkstra"};
    char *agm_conjunta[] = {"grafo.exe", "--modo", "agm",
        "--estrutura", "conjunta"};
    char *gulosa_conjunta[] = {"grafo.exe", "--modo", "coloracao_gulosa",
        "--estrutura", "conjunta"};
    char *coloracao_com_k[] = {"grafo.exe", "--modo", "coloracao_gulosa",
        "--k", "4"};
    char *coloracao_com_raio[] = {"grafo.exe", "--modo", "coloracao_exata",
        "--raio-km", "10"};
    char *coloracao_com_dot[] = {"grafo.exe", "--modo", "coloracao_exata",
        "--dot", "x.dot"};
    char *coloracao_com_mapa[] = {"grafo.exe", "--modo", "coloracao_welsh_powell",
        "--dot-mapa", "x.dot"};
    OpcoesExecucao opcoes;

    assert(execucao_ler_opcoes(QUANTIDADE(desconhecido), desconhecido, &opcoes) == -1);
    assert(execucao_ler_opcoes(QUANTIDADE(agm_conjunta), agm_conjunta, &opcoes) == -1);
    assert(execucao_ler_opcoes(QUANTIDADE(gulosa_conjunta), gulosa_conjunta, &opcoes) == -1);
    assert(execucao_ler_opcoes(QUANTIDADE(coloracao_com_k), coloracao_com_k, &opcoes) == -1);
    assert(execucao_ler_opcoes(QUANTIDADE(coloracao_com_raio), coloracao_com_raio, &opcoes) == -1);
    assert(execucao_ler_opcoes(QUANTIDADE(coloracao_com_dot), coloracao_com_dot, &opcoes) == -1);
    assert(execucao_ler_opcoes(QUANTIDADE(coloracao_com_mapa), coloracao_com_mapa, &opcoes) == -1);
}

static void teste_fluxo_da_fase1_continua_valido(void)
{
    char *candidato_k[] = {"grafo.exe", "--modo", "candidato", "--k", "4"};
    char *k_solto[] = {"grafo.exe", "--k", "4"};
    char *conjunta[] = {"grafo.exe", "--estrutura", "conjunta"};
    char *posicional[] = {"grafo.exe", "dados.csv", "10"};
    char *ajuda[] = {"grafo.exe", "--help"};
    OpcoesExecucao opcoes;

    assert(execucao_ler_opcoes(QUANTIDADE(candidato_k), candidato_k, &opcoes) == 1);
    assert(opcoes.candidato.k == 4U);
    assert(execucao_ler_opcoes(QUANTIDADE(k_solto), k_solto, &opcoes) == -1);
    assert(execucao_ler_opcoes(QUANTIDADE(conjunta), conjunta, &opcoes) == 1);
    assert(opcoes.estrutura == GRAFO_ESTRUTURA_CONJUNTA);
    assert(execucao_ler_opcoes(QUANTIDADE(posicional), posicional, &opcoes) == 1);
    assert(strcmp(opcoes.dataset, "dados.csv") == 0);
    assert(opcoes.limite == 10U);
    assert(execucao_ler_opcoes(QUANTIDADE(ajuda), ajuda, &opcoes) == 0);
}

int main(void)
{
    teste_padroes_da_fase1_preservados();
    teste_modos_de_cabeamento_e_interferencia_mantem_padroes();
    teste_modos_medidos_usam_padroes_da_fase2();
    teste_modo_medido_respeita_limite_estrutura_e_saida();
    teste_agm_aceita_k_raio_e_mapas();
    teste_recusas_dos_modos_medidos();
    teste_fluxo_da_fase1_continua_valido();
    puts("Testes da leitura de opcoes passaram.");
    return 0;
}
