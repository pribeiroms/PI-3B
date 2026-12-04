#include <stddef.h>

#include "memoria_contador.h"

/* Com -Wl,--wrap=<funcao>, o ligador troca as chamadas a <funcao> por
 * __wrap_<funcao> e deixa __real_<funcao> apontando para a original. */
void *__real_malloc(size_t tamanho);
void *__real_calloc(size_t quantidade, size_t tamanho);
void *__real_realloc(void *bloco, size_t tamanho);
void __real_free(void *bloco);

static long vivas;
static size_t total;
static size_t alvo;

void memoria_reiniciar(void)
{
    vivas = 0L;
    total = 0U;
    alvo = 0U;
}

long memoria_vivas(void)
{
    return vivas;
}

size_t memoria_total(void)
{
    return total;
}

void memoria_falhar_na(size_t n)
{
    alvo = n == 0U ? 0U : total + n;
}

/* Conta a tentativa e diz se esta e a que deve falhar. */
static int deve_falhar(void)
{
    ++total;
    if (alvo != 0U && total == alvo) {
        alvo = 0U;
        return 1;
    }
    return 0;
}

void *__wrap_malloc(size_t tamanho)
{
    void *bloco;

    if (deve_falhar()) return NULL;
    bloco = __real_malloc(tamanho);
    if (bloco != NULL) ++vivas;
    return bloco;
}

void *__wrap_calloc(size_t quantidade, size_t tamanho)
{
    void *bloco;

    if (deve_falhar()) return NULL;
    bloco = __real_calloc(quantidade, tamanho);
    if (bloco != NULL) ++vivas;
    return bloco;
}

void *__wrap_realloc(void *bloco, size_t tamanho)
{
    void *novo;

    if (deve_falhar()) return NULL;
    novo = __real_realloc(bloco, tamanho);
    if (bloco == NULL && novo != NULL) ++vivas;
    else if (bloco != NULL && tamanho == 0U && novo == NULL) --vivas;
    return novo;
}

void __wrap_free(void *bloco)
{
    if (bloco != NULL) --vivas;
    __real_free(bloco);
}
