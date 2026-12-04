# Teste de integração da Fase II — #91

## Escopo executado

O fluxo completo da Fase II foi executado sobre os subconjuntos densos reais
(`data/subconjuntos/fase2/opencellid_denso_n{100,500,1000,5000}.csv`), em lista e
em matriz, nos modos `agm`, `coloracao_gulosa` e `coloracao_welsh_powell`. A
coloração exata foi executada nos subconjuntos N = 10 e N = 20.

```powershell
mingw32-make test-integracao-fase2
```

O alvo encadeia `test` (17 binários, incluindo `test-vazamentos`),
`test-fluxo-fase2`, `test-exportar` e `tests/test_integracao_fase2.ps1`. Para
executar só o roteiro de integração, com tamanhos escolhidos:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_integracao_fase2.ps1 -Tamanhos 100,500 -TamanhosExata 10
```

Parâmetros do roteiro: `-Tamanhos` (padrão `100,500,1000,5000`),
`-TamanhosExata` (padrão `10,20`) e `-CsvFinal` (copia o CSV consolidado de
medições para o caminho informado). Em todas as execuções o roteiro usa
`--limite 0`, para que o N=5000 não seja truncado pelo limite padrão de 1000.

## O que o roteiro verifica

Para cada combinação de subconjunto, modo e estrutura:

- código de saída 0, linha do CSV com o algoritmo e a estrutura esperados,
  `status` ok, número de vértices igual a N, memória do grafo positiva e tempo
  não negativo;
- `agm`: arestas selecionadas = vértices − árvores geradas; o CSV de arestas
  exportado tem uma linha por aresta selecionada e a soma dos `peso_km` confere
  com o custo da AGM (tolerância para arredondamento);
- coloração: a saída da aplicação traz `Coloracao valida: sim`; o CSV de 
  vértices exportado tem N linhas, `canal = cor + 1` em todas
  e o maior índice de cor + 1 é igual a `numero_cores`.

Depois das execuções, compara lista e matriz em cada subconjunto e modo
(vértices, arestas do grafo, custo e arestas da AGM, número de cores) e confere
que a coloração exata nunca usa mais cores que a gulosa. Qualquer divergência
interrompe o roteiro com erro.

## Evidências reproduzíveis

Cada execução cria `build/integracao-fase2-<identificador>/` com o CSV de
medições (`medicoes.csv`) e os CSVs exportados. O roteiro imprime uma linha por
execução e uma tabela-resumo no fim. Como `results/` e `build/` não são
versionados, as evidências desta página são a tabela abaixo e o comando para
reproduzi-las.

## Execução observada em 03/12/2026

Ambiente: Windows, GCC do w64devkit. Base: `dd8920e` (`feature/dev` após os PRs
#117, #118 e #119) mais os commits da #91. Resultado do alvo
`test-integracao-fase2`: todas as etapas passaram.

### AGM (Kruskal)

Lista e matriz produziram o mesmo custo e as mesmas arestas do grafo candidato.

| N | Arestas do grafo candidato | Fibra mínima (km) | Memória do grafo, lista (bytes) | Memória do grafo, matriz (bytes) |
| ---: | ---: | ---: | ---: | ---: |
| 100 | 383 | 9,9030 | 38.968 | 152.680 |
| 500 | 1.902 | 44,1910 | 173.320 | 2.207.848 |
| 1.000 | 3.750 | 80,0021 | 343.944 | 8.675.432 |
| 5.000 | 18.987 | 440,1286 | 2.222.200 | 546.504.808 |

No N=100, a AGM selecionou 99 arestas em uma árvore.

### Coloração

Lista e matriz produziram o mesmo número de cores em todos os modos.

| N | Arestas de interferência | Cores (gulosa) | Cores (Welsh-Powell) | Memória, lista (bytes) | Memória, matriz (bytes) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 100 | 1.026 | 37 | 37 | 106.696 | 58.472 |
| 500 | 9.204 | 58 | 54 | 867.880 | 454.760 |
| 1.000 | 22.277 | 77 | 73 | 1.921.368 | 974.952 |
| 5.000 | 187.522 | 158 | 152 | 15.816.904 | 15.138.920 |

Welsh-Powell usou menos cores que a gulosa a partir de N=500 e empatou no N=100.
Como o grafo de interferência é denso, a matriz ocupou menos memória que a lista
em todos os tamanhos medidos.

### Coloração exata

| N | Arestas | Cores (exata) | Cores (gulosa) | Tempo, lista | Tempo, matriz |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 10 | 16 | 5 | 5 | 0,02 ms | 0,04 ms |
| 20 | 73 | 10 | 10 | 16,9 s | 27,0 s |

No N=20 a exata levou de 16 a 27 s em três execuções (16,3 a 16,9 s em lista;
26,9 a 27,0 s em matriz), perto do limite de 60 s do programa. Por isso o
roteiro usa N = 10 e 20 por padrão; os subconjuntos N = 30 e 40 **não foram
executados**.

### Memória da matriz

A matriz de pesos do AGM em N=5.000 ocupou 546.504.808 bytes (cerca de 521 MiB).
As quatro medições são compatíveis com uma capacidade que parte de 128 e dobra
(`dobrar_capacidade` em `src/grafo.c`): para N=5.000 a capacidade é 8.192, e
8.192² × 8 bytes = 536.870.912 bytes. Consequência: de 4.097 a 8.192 vértices a
matriz de pesos custa o mesmo. As estimativas seguem o modelo de alocações
descrito em [MEDICAO_MEMORIA.md](MEDICAO_MEMORIA.md).

## Limites

- Os tempos desta execução são de uma única rodada e variam entre execuções (o
  N=100 da gulosa em lista mediu 0,052 ms e 0,015 ms em duas rodadas). Não são
  benchmark; a comparação repetida da coloração está em
  [BENCHMARK_COLORACAO.md](BENCHMARK_COLORACAO.md).
- O roteiro exige que a aplicação reporte `Coloracao valida: sim` (resultado de
  `coloracao_validar`, chamada em `src/algoritmos_fase2.c`), mas não refaz a
  verificação de forma independente de que vértices adjacentes têm cores
  diferentes. Essa garantia vem da validação interna e dos testes
  `test_coloracao` e `test_coloracao_propriedades`.
- A estrutura conjunta é recusada na medição, por decisão da API; a recusa é
  coberta por `test-fluxo-fase2`. Falhas de alocação são cobertas por
  `test-vazamentos`. A exportação de CSVs é coberta por `test-exportar`.
- O roteiro não confere o hash dos subconjuntos; isso é feito por
  `mingw32-make subconjuntos-check`.