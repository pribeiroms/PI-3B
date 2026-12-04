# Benchmark experimental da AGM — issue #77

O roteiro `scripts/benchmark_agm.ps1` executa o modo `--modo agm` cinco vezes
por subconjunto, separadamente para lista e matriz. Usa os oito subconjuntos
densos da Fase II da issue #70 (`N=10, 20, 30, 40, 100, 500, 1.000 e 5.000`),
com `--limite 0` para carregar cada arquivo inteiro. Os CSVs gerados ficam em
`results/agm_lista.csv` e `results/agm_matriz.csv`.

Os números vêm do CSV de medições que o próprio programa grava, não do texto
impresso no terminal: o roteiro passa `--saida` apontando para um arquivo
temporário, apagado antes de cada execução, e lê a única linha que sobra. Com
isso o tempo registrado é o do algoritmo, medido por dentro, e uma mudança de
redação na saída do programa não quebra a coleta.

## Indicadores e interpretação

- `vertices` e `arestas` descrevem o grafo candidato de cabeamento construído
  antes de Kruskal.
- `tempo_kruskal_ms` é o tempo do algoritmo, medido dentro do programa com
  cronômetro de alta resolução. Não inclui leitura do dataset, construção do
  grafo candidato nem detecção de cruzamentos.
- `tempo_processo_ms` é o tempo do processo inteiro, cronometrado pelo roteiro.
  Inclui tudo o que a coluna anterior exclui, mais a abertura do processo.
  Serve de referência; a medida do algoritmo é a coluna anterior.
- `memoria_grafo_bytes` é a estimativa de #86 para os blocos requisitados ao
  alocador pela estrutura do grafo candidato na representação selecionada.
  Não é RSS nem pico de memória do processo.
- `memoria_auxiliar_bytes` é o pico que o Kruskal aloca por conta própria:
  Union-Find, cópia ordenada das arestas e floresta de saída. Em `N = 1.000` são
  237.168 bytes, dos quais 90.000 são a cópia das arestas — o único termo que
  cresce com E, e não com V.
- `custo_agm_km` é a soma dos pesos das arestas escolhidas por Kruskal.
- `status` vem do programa e deve ser `ok` em todas as linhas; o roteiro aborta
  a coleta se vier outra coisa.

As cinco medições preservam cada repetição no CSV; agregações como média e
desvio padrão devem ser calculadas por `estrutura` e `vertices`, sem descartar
as observações individuais.

## Reprodução

```powershell
mingw32-make all
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/benchmark_agm.ps1 -Estrutura lista -Repeticoes 5 -Saida results/issue77-lista-SEUNOME.csv
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/benchmark_agm.ps1 -Estrutura matriz -Repeticoes 5 -Saida results/issue77-matriz-SEUNOME.csv
```

Substitua `SEUNOME` por um identificador curto antes de executar. Assim cada
colaborador grava arquivos próprios; o roteiro também recusa sobrescrever uma
saída existente. Rode os comandos em sequência e devolva os dois CSVs. Cada
linha inclui identificador da coleta, repetição, compilador, sistema e
processador. Não é necessário enviar os logs temporários da pasta `build/`.

Se o roteiro detectar uma falha, envie também o texto completo do erro e o
log indicado em `build/agm-...stderr.log` ou `build/agm-...stdout.log`. Não
edite os CSVs antes de devolvê-los.