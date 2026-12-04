#ifndef MEMORIA_CONTADOR_H
#define MEMORIA_CONTADOR_H

#include <stddef.h>

/* Contador de alocacoes para os testes de vazamento (issue #90).
 *
 * So funciona quando o executavel e ligado com
 *   -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free
 * que redireciona as chamadas de todo o codigo do projeto (nao as da propria
 * biblioteca C) para as funcoes deste modulo.
 *
 * Existe porque o AddressSanitizer nao esta disponivel no w64devkit. Alem de
 * contar, permite simular falta de memoria: a n-esima alocacao a partir de um
 * ponto devolve NULL, o que exercita os caminhos de erro dos algoritmos.
 */

/* Zera a contagem de blocos vivos, o total de alocacoes e a falha armada. */
void memoria_reiniciar(void);

/* Blocos alocados e ainda nao liberados. Negativo indica free de um bloco que
 * foi alocado antes do ultimo memoria_reiniciar. */
long memoria_vivas(void);

/* Tentativas de alocacao desde o ultimo memoria_reiniciar, inclusive as que
 * falharam. */
size_t memoria_total(void);

/* Arma a falha da n-esima tentativa de alocacao a partir de agora (1 = a
 * proxima). Apenas essa tentativa falha. n == 0 desarma. */
void memoria_falhar_na(size_t n);

#endif
