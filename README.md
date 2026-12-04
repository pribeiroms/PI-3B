# Projeto Integrador 3B — Grafos em C

Aplicação em C para modelar uma rede de telecomunicações como grafo e analisar
a condição necessária de Euler e cruzamentos no traçado das conexões. A Fase II
calcula a árvore geradora mínima (Kruskal) do grafo candidato de fibra e colore o
grafo de interferência (canais de rádio), medindo tempo e memória em lista e
matriz.

A aplicação local integra o fluxo principal: carregar o dataset,
selecionar o limite de vértices e a estrutura (lista ou matriz), construir o
grafo, executar as análises, exibir e registrar os resultados.

## Estrutura

```text
include/ Interfaces públicas (`.h`)
src/ Implementações e ponto de entrada da aplicação
data/ Datasets de entrada versionados
tests/ Testes automatizados
results/ Resultados gerados por execuções (não versionados)
docs/ Documentação técnica e de entrega
```

## Pré-requisitos

- Ambiente validado: Windows com MinGW GCC 6.3.0 e `mingw32-make`.
- PowerShell para os roteiros de teste do fluxo e de integração.
- Python 3 para gerar e verificar os subconjuntos do protocolo experimental.
- Executar os comandos na raiz do projeto; os caminhos padrão são relativos a ela.

O código usa C11. O Makefile e os roteiros atuais contêm comandos específicos de
Windows; execução em outros sistemas ainda não foi validada.

## Dataset utilizado

O projeto usa o [OpenCelliD](https://www.opencellid.org/), filtrado para o Brasil, versionado em [`data/opencellid_brasil_filtrado.csv`](data/opencellid_brasil_filtrado.csv) (62.604 registros). Veja [docs/DATASET.md](docs/DATASET.md) para como o dataset foi escolhido e preparado, e [docs/MODELAGEM_GRAFO.md](docs/MODELAGEM_GRAFO.md) para a regra de conexão entre antenas.

### Formato dos dados

O CSV segue o formato do OpenCelliD, com cabeçalho `radio,mcc,net,area,cell,lat,lon,range,samples,...`:

| Coluna | Significado |
|---|---|
| `radio` | Tecnologia de rádio (GSM, UMTS, LTE etc.) |
| `mcc` | Código do país da operadora |
| `net` | Código da operadora (MNC) |
| `area` | Código da área/localização |
| `cell` | Identificador da célula/antena |
| `lat`, `lon` | Coordenadas geográficas da antena |
| `range` | Alcance estimado da antena, em metros |
| `samples` | Quantidade de amostras usadas para estimar a posição |

## Compilação e execução

No terminal, na raiz do projeto:

```sh
mingw32-make
mingw32-make run
mingw32-make test
```

O alvo `test` compila e executa os 17 binários de teste das duas fases, incluindo
a verificação de vazamentos de memória da Fase II.

Para executar a modelagem geográfica da Fase I com o dataset versionado:

```sh
mingw32-make run
```

Consulte [docs/MODELAGEM_GRAFO.md](docs/MODELAGEM_GRAFO.md) para a regra de
conexão entre antenas e a interpretação do resultado de cruzamentos.

Os subconjuntos reproduzíveis para testes de estresse (N=100, 500, 1.000 e
5.000), suas contagens e a geração estão descritos em
[docs/PROTOCOLO_EXPERIMENTAL.md](docs/PROTOCOLO_EXPERIMENTAL.md). O benchmark
repetido da lista está em [docs/BENCHMARK_LISTA.md](docs/BENCHMARK_LISTA.md),
com dados brutos em `data/benchmarks/benchmark_lista.csv`.

Para executar novas repetições da lista e salvá-las em `results/`:

```sh
mingw32-make benchmark-lista
```

Os executáveis são gerados em `build/`. Para removê-los:

```sh
mingw32-make clean
```

No Windows sem `make`, compile diretamente com GCC:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/main.c src/grafo.c src/dataset.c src/analise_planaridade.c src/execucao.c -o grafo.exe -lm
./grafo.exe
```

O relatório consolidado da issue #17 e suas dependências estão em
[docs/ANALISE_PLANARIDADE.md](docs/ANALISE_PLANARIDADE.md).

O fluxo da aplicação aceita opções e salva resultados em CSV:

```sh
./build/grafo.exe --limite 1000 --estrutura conjunta --saida results/execucoes.csv
```

Consulte [docs/FLUXO_APLICACAO.md](docs/FLUXO_APLICACAO.md) para uso,
validação, seleção entre estruturas, estimativa de memória e contagem de
cruzamentos.

A metodologia da estimativa de memória e suas limitações estão em
[docs/MEDICAO_MEMORIA.md](docs/MEDICAO_MEMORIA.md).

### Exemplo de execução

```text
Dataset: data/opencellid_brasil_filtrado.csv
Limite de vertices: 1000 (0 = todos)
Estrutura: lista e matriz simultaneas (conjunta).
Registros invalidos ignorados: 0
Tempos de CPU em ms (-1 = indisponivel):
Leitura: 12.000
Construcao: 3.000
Euler: 0.000
Cruzamentos: 7.000
Detalhamento dos cruzamentos:
  Aresta 21 (antenas 76-77) x Aresta 62 (antenas 140-136)
  Aresta 481 (antenas 774-825) x Aresta 529 (antenas 848-874)
Total da execucao: 23.000
Memoria estimada em bytes (modelo das alocacoes do grafo):
Comum: 65632
Lista de adjacencia: 94208
Matriz de adjacencia: 1114208

Analise consolidada de planaridade
Vertices: 1000
Arestas: 637
Condicao de Euler: E <= 3V - 6 atendida; planaridade inconclusiva.
Quantidade de cruzamentos: 2
Conclusao: Foram detectados cruzamentos no tracado dos cabos; avaliar isolamento ou alteracao das rotas.
Limitacoes: a condicao de Euler, isoladamente, nao constitui um teste completo de planaridade. Cruzamentos no desenho atual nao provam, por si so, que o grafo seja nao planar.
Resultados acrescentados em: results/execucoes.csv
```

Para executar a validação integrada disponível:

```sh
mingw32-make test-integracao
```

O teste completo gera logs, CSV e resumo em `results/integracao-<identificador>/`.
Consulte [docs/TESTE_INTEGRACAO_FASE1.md](docs/TESTE_INTEGRACAO_FASE1.md)
para os resultados observados.

### Fase II: AGM, coloração, medição e exportação

Sem `--modo`, a aplicação executa o fluxo da Fase I. A Fase II acrescenta os
modos abaixo, escolhidos por `--modo`:

| Modo | O que faz |
| --- | --- |
| `candidato` | Constrói o grafo candidato de cabeamento; relata vértices, arestas, componentes e fibra total. |
| `interferencia` | Constrói o grafo de interferência entre torres; relata vértices, arestas e grau máximo. |
| `agm` | Floresta geradora mínima por Kruskal sobre o grafo candidato (fibra mínima, em km). |
| `coloracao_gulosa`, `coloracao_welsh_powell`, `coloracao_exata` | Coloração do grafo de interferência (canais de rádio). |

Regras dos modos `agm` e `coloracao_*`:

- Medem o algoritmo e **acrescentam uma linha** a `results/fase2_medicoes.csv`
  (ou ao arquivo de `--saida`).
- Usam `--estrutura lista` (padrão) ou `matriz`. A estrutura `conjunta` é
  recusada, com código de saída 2.
- Os modos de coloração não aceitam `--dot` nem `--dot-mapa`.
- A coloração exata para depois de 60 s e registra o limite no CSV.
- `--k` e `--raio-km` calibram o grafo candidato nos modos `candidato` e `agm`
  (padrões: k = 6 e raio de 50 km).
- O padrão de `--limite` é 1000; `--limite 0` carrega todos os registros
  válidos. Nos subconjuntos com mais de 1.000 registros (N = 5.000), use
  `--limite 0`.
- Códigos de saída: 0 (sucesso), 1 (erro) e 2 (argumentos inválidos).

Exemplos com o subconjunto denso de 100 antenas:

```sh
./build/grafo.exe --dataset data/subconjuntos/fase2/opencellid_denso_n100.csv --limite 0 --modo agm --estrutura lista
./build/grafo.exe --dataset data/subconjuntos/fase2/opencellid_denso_n100.csv --limite 0 --modo coloracao_welsh_powell --estrutura matriz --exportar results/n100_cores
```

Saída esperada do primeiro comando (os tempos variam entre execuções):

```text
Dataset: data/subconjuntos/fase2/opencellid_denso_n100.csv
Limite de vertices: 0 (0 = todos)
Estrutura: lista de adjacencia.

Floresta geradora minima por Kruskal (Fase II)
Vertices: 100
Arestas selecionadas: 99
Arvores geradas: 1
Fibra minima: 9.9030 km
Cruzamentos no grafo candidato: 438
Cruzamentos na AGM: 0
```

O CSV de medição tem cabeçalho fixo e é recusado se o arquivo existente tiver
outro cabeçalho:

```text
data_utc,algoritmo,estrutura,limite_n,vertices,arestas,tempo_ms,memoria_grafo_bytes,memoria_auxiliar_bytes,custo_agm_km,numero_cores,status
```

`--exportar prefixo` grava CSVs para figuras: `<prefixo>_vertices.csv`
(coordenadas e, na coloração, cor e canal) e, no `agm`, `<prefixo>_arestas.csv`
(peso em km). Para converter um `.dot` em imagem (exige o Graphviz):

```sh
mingw32-make png-dot DOT_ENTRADA=arquivo.dot
```

Alvos de teste da Fase II:

```sh
mingw32-make test-fluxo-fase2       # fluxo medido, com 4 antenas
mingw32-make test-exportar          # exportação de CSVs da AGM e da coloração
mingw32-make test-vazamentos        # vazamentos e falhas de alocação
mingw32-make test-integracao-fase2  # tudo acima + dataset real (N = 100 a 5.000)
```

Consulte [docs/TESTE_INTEGRACAO_FASE2.md](docs/TESTE_INTEGRACAO_FASE2.md) para os
resultados observados, [docs/AGM_FASE2.md](docs/AGM_FASE2.md) e
[docs/COLORACAO.md](docs/COLORACAO.md) para os algoritmos e
[docs/BENCHMARK_COLORACAO.md](docs/BENCHMARK_COLORACAO.md) para a comparação
entre gulosa e exata.

## Revisão e entrega

A revisão da #36 e os critérios de liberação estão em
[docs/REVISAO_FASE1.md](docs/REVISAO_FASE1.md).
O [guia de entrega](docs/ENTREGA.md) organiza os documentos e a sequência final
de validação.

## Contribuição

As regras de branches, commits, Pull Requests, revisão de código e convenções de
programação estão em [CONTRIBUTING.md](CONTRIBUTING.md).