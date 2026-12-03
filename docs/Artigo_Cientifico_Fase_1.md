# Telecomunicações: Fase I – Topologia e Conectividade

**Paula Ribeiro, Miguel Ferreira, Aluisio Veloso, Vitor Alexandre, André Rodrigo**

Ciência da Computação – Instituto de Educação Superior de Brasília (IESB)
Brasília – DF – Brasil

---

***Abstract.*** *This paper presents the methodology of Phase I of a project that models a telecommunications antenna network as a geographic graph, checks its planarity and geometrically analyzes the cable routes between antennas. The model uses a Brazilian subset of the OpenCelliD database, with 62,604 records, and connects each antenna to the nearest eligible one according to its estimated range. The graph is stored as an adjacency list, an adjacency matrix and an edge vector. Planarity is assessed with Euler's inequality, and route crossings are detected with a segment intersection test. Stress tests increase the data volume to identify the scale at which the quadratic costs become unfeasible. The implementation was written in C, without external graph libraries.*

***Resumo.*** *Este artigo apresenta a metodologia da Fase I de um projeto que modela uma rede de antenas de telecomunicações como um grafo geográfico, verifica sua planaridade e analisa geometricamente as rotas de cabos entre as antenas. O modelo utiliza um recorte brasileiro da base OpenCelliD, com 62.604 registros, e liga cada antena à antena elegível mais próxima, de acordo com seu alcance estimado. O grafo é mantido em lista de adjacência, matriz de adjacência e vetor de arestas. A planaridade é avaliada pela desigualdade de Euler, e os cruzamentos de rotas são detectados por um teste de interseção de segmentos. Testes de estresse aumentam o volume de dados para identificar a escala a partir da qual os custos quadráticos se tornam inviáveis. A implementação foi feita em linguagem C, sem bibliotecas externas de grafos.*

---

## 1. Introdução

As redes de telecomunicações móveis dependem de uma infraestrutura física densa de estações-base e antenas para garantir cobertura e qualidade de serviço. No planejamento e na auditoria topológica dessas redes, compreender como os enlaces de interligação se distribuem geograficamente é essencial para evitar sobreposições físicas de cabos subterrâneos ou aéreos, reduzir custos de isolamento e identificar gargalos estruturais de conectividade.

O objetivo da Fase I deste estudo é modelar uma rede real de antenas celulares como um grafo simples, não direcionado e sem pesos, respondendo a perguntas fundamentais de negócio sobre topologia e conectividade: quantas conexões elegíveis podem ser estabelecidas com base na proximidade geográfica e no alcance estimado das torres, se a malha resultante admite uma representação planar e onde ocorrem cruzamentos geométricos entre rotas candidatas. Para viabilizar o controle estrito de memória e a análise empírica da escalabilidade das estruturas de dados, todo o sistema foi desenvolvido do zero em linguagem C.

## 2. Trabalhos Relacionados

A modelagem de redes de infraestrutura por meio de grafos e a análise de suas propriedades topológicas possuem ampla fundamentação na literatura clássica de Ciência da Computação. Cormen et al. (2009) e Sedgewick e Wayne (2011) formalizam as representações em lista de adjacência, matriz de adjacência e lista de arestas, destacando o compromisso entre consumo espacial quadrático *O*(*V*²) e eficiência em grafos esparsos *O*(*V* + *E*). Knuth (1998) aprofunda as técnicas de manipulação de estruturas em baixo nível e algoritmos geométricos combinatórios.

No domínio específico de redes celulares, a disponibilidade de bases colaborativas georreferenciadas como o OpenCelliD (Unwired Labs, 2026) permite extrair topologias reais para validação algorítmica. Enquanto ferramentas comerciais de Sistemas de Informação Geográfica (SIG) abstraem as estruturas internas, este trabalho implementa nativamente em C o ciclo completo de ingestão de CSV, aplicação da desigualdade de planaridade de Euler (*E* ≤ 3*V* − 6), teste vetorial de interseção de segmentos e exportação visual em formato Graphviz DOT.

## 3. Metodologia

Esta seção descreve a metodologia da Fase I, cujo objetivo é modelar uma rede de antenas de telecomunicações como um grafo geográfico, verificar sua planaridade e analisar geometricamente as rotas de cabos entre as antenas. A implementação foi feita em linguagem C, com estruturas de dados e algoritmos próprios, sem bibliotecas externas de grafos.

### 3.1. Conjunto de dados

Foi utilizado um recorte brasileiro da base OpenCelliD (Unwired Labs, 2026), uma base aberta e colaborativa de observações de redes celulares. A base é distribuída em arquivos CSV por país, e suas posições são estimativas derivadas de observações com GPS. As coordenadas, portanto, não correspondem à localização física confirmada das torres, e essa limitação é considerada na interpretação dos resultados.

O arquivo empregado contém 62.604 registros, todos com identificador de célula, tecnologia e coordenadas válidas. A Tabela 1 apresenta a distribuição por tecnologia.

| Tecnologia | Registros | Proporção |
|:----------:|----------:|----------:|
| LTE        | 53.830    | 86,0%     |
| UMTS       | 6.326     | 10,1%     |
| GSM        | 1.651     | 2,6%      |
| NR (5G)    | 797       | 1,3%      |

**Tabela 1.** Distribuição dos registros por tecnologia.

Cada registro possui nove campos: *radio* (tecnologia celular); *mcc* e *net* (país e operadora); *area* e *cell* (área e célula, que identificam a antena); *lat* e *lon* (posição em graus decimais); *range* (alcance estimado, em metros); e *samples* (número de observações que contribuíram para a estimativa).

A escolha do conjunto de dados se justifica por quatro razões: o volume, muito superior ao mínimo de 1.000 registros exigido; o georreferenciamento de todos os registros, que permite calcular distâncias e representar a rede espacialmente; a presença do campo *range*, que fundamenta a regra de conexão; e a aderência ao domínio de telecomunicações. Além disso, o formato CSV simples, com nove colunas escalares, permite a leitura sequencial em C sem dependências externas.

### 3.2. Preparação dos dados

O arquivo original não é modificado. A leitura é feita linha a linha, e o programa valida o cabeçalho (*radio,mcc,net,area,cell,lat,lon,range,samples*), a conversão numérica dos nove campos e o domínio dos valores: latitude entre −90 e 90, longitude entre −180 e 180 e alcance finito e não negativo. Registros malformados ou fora do domínio são descartados e contabilizados em um relatório de carregamento, que informa o número de linhas lidas, de registros carregados e de registros inválidos. Falhas de abertura, de leitura ou de cabeçalho interrompem a execução com mensagem de erro.

Um parâmetro de limite permite carregar apenas os *n* primeiros registros válidos, e o valor zero carrega todos. Por padrão, a validação inicial utiliza as primeiras 1.000 antenas, tamanho compatível com a verificação de cruzamentos por comparação de pares de arestas.

### 3.3. Modelagem do grafo

O problema é modelado como um grafo simples, não direcionado e sem peso *G* = (*V*, *E*). Cada registro válido representa uma antena e, portanto, um vértice de *V*, posicionado em suas coordenadas (*lat*, *lon*). Cada aresta de *E* representa uma rota possível de cabo subterrâneo entre duas antenas e é desenhada como o segmento de reta entre suas posições. Laços e arestas paralelas são rejeitados na inserção.

Duas antenas *u* e *v* são elegíveis para conexão quando possuem o mesmo *mcc*, *net* e *area* e quando a distância *d*(*u*, *v*) entre elas satisfaz

*d*(*u*, *v*) ≤ *r*(*u*) + *r*(*v*),      (1)

em que *r*(·) é o alcance estimado. A distância geodésica é calculada pela fórmula de Haversine, com raio terrestre de 6.371 km. Para evitar uma malha completa de cabos, que não representaria uma planta econômica, cada antena é ligada apenas à antena elegível mais próxima. Pares em que a escolha é mútua geram uma única aresta. A construção compara todos os pares de vértices e tem custo *O*(*V*²).

### 3.4. Estruturas de representação

O grafo é mantido simultaneamente em três representações, atualizadas de forma consistente a cada inserção. A primeira é a lista de adjacência, um vetor de listas encadeadas com inserção no início, adequada à iteração sobre os vizinhos e com espaço *O*(*V* + *E*). A segunda é a matriz de adjacência, uma matriz quadrada de bytes que permite testar a adjacência em tempo *O*(1), com espaço *O*(*V*²). A terceira é o vetor de arestas, que armazena os pares (origem, destino) e é usado na análise geométrica e na recuperação dos segmentos.

Os vetores de vértices e de arestas crescem por duplicação de capacidade, iniciando em 128 posições. A ordem da matriz e das listas de adjacência também dobra quando esgotada. A inserção de uma aresta verifica duplicidade percorrendo a lista de adjacência, com custo proporcional ao grau do vértice. A matriz tem custo quadrático de memória: com 62.604 vértices, a ordem alocada seria de 65.536 e a matriz ocuparia cerca de 4 GiB, o que limita a escala dos experimentos com essa representação.

### 3.5. Validação de planaridade

A planaridade é avaliada com base na fórmula de Euler. Todo grafo simples planar com *V* ≥ 3 satisfaz a desigualdade

*E* ≤ 3*V* − 6,      (2)

em que *V* é o número de vértices e *E* o número de arestas. Trata-se de uma condição necessária, mas não suficiente. O resultado é classificado em três casos: *não aplicável* (*V* < 3, evitando *underflow* em inteiros sem sinal); *não planar* (*E* > 3*V* − 6, caso em que o grafo certamente não é planar); e *inconclusivo* (a desigualdade é satisfeita, mas o teste isolado não garante a planaridade, tendo como contraexemplo o grafo *K*₃,₃, com *V* = 6 e *E* = 9). O teste tem custo *O*(1), dados *V* e *E*.

### 3.6. Análise geométrica

Para verificar se a planta de cabos possui cruzamentos, cada par de arestas que não compartilha vértices é testado quanto à interseção de segmentos. O teste utiliza o sinal da orientação (produto vetorial) de três pontos, tratando a longitude como abscissa e a latitude como ordenada, em uma aproximação plana adequada a regiões pequenas.

Dois segmentos *AB* e *CD* se cruzam quando *C* e *D* ficam em lados opostos da reta que contém *AB* e, simultaneamente, *A* e *B* ficam em lados opostos da reta que contém *CD*. Casos colineares ou de simples toque não são contados como cruzamento. Se ao menos um cruzamento é encontrado, conclui-se que a planta exige isolamento ou nova rota para o cabo. A verificação tem custo *O*(*E*²), o que a torna o principal gargalo para conjuntos grandes de dados.

### 3.7. Ambiente experimental

O código foi compilado com GCC por meio de um Makefile, em ambiente Windows com MinGW. Os experimentos são reproduzíveis executando o binário com o caminho do arquivo CSV e o limite de registros como argumentos. O código é organizado em módulos (grafo, dataset, análise de planaridade, exportação DOT e programa principal), com cabeçalhos em diretório próprio e testes automatizados baseados em asserções cobrindo casos típicos, casos-limite (como *K*₄ planar, *K*₅ não planar e *K*₃,₃ inconclusivo para Euler) e entradas inválidas.

### 3.8. Métricas de desempenho

As métricas foram definidas em função do número de antenas carregadas: tempo de carregamento e validação do CSV; tempo de construção das conexões; tempo da verificação de cruzamentos e da validação de Euler; número de vértices, arestas e cruzamentos encontrados; razão *E* / (3*V* − 6), como indicador de folga em relação ao limite de Euler; número de registros inválidos descartados; e consumo de memória das representações, em especial da matriz de adjacência.

### 3.9. Testes de estresse

Os testes de estresse avaliam o comportamento do sistema com o aumento do volume de dados. A carga do conjunto de dados real é incrementada progressivamente por meio do parâmetro de limite, partindo de 100 e 1.000 registros até o conjunto completo, e as métricas da Seção 3.8 são medidas em cada escala, verificando a validade das estruturas após as expansões sucessivas de capacidade, a simetria entre lista e matriz e a escala em que os custos quadráticos se tornam inviáveis.

## 4. Resultados e Discussão

Os experimentos executados sobre subconjuntos crescentes da base OpenCelliD (*V* = 100, 500, 1.000 e 5.000 vértices, com 5 repetições por escala) confirmaram a esparsidade característica da rede modelada pela regra de vizinho elegível mais próximo. A Tabela 2 sintetiza as métricas estruturais e de desempenho médio de CPU obtidas nas execuções.

| Vértices (V) | Arestas (E) | E/(3V−6) | Cruzamentos | Memória lista (B) | CPU cruz. (ms) | CPU total (ms) |
|-------------:|------------:|---------:|------------:|------------------:|---------------:|---------------:|
| 100          | 2           | 0,007    | 0           | 7.760             | 0,00           | 0,60           |
| 500          | 48          | 0,032    | 0           | 28.464            | 0,00           | 1,00           |
| 1.000        | 186         | 0,062    | 7           | 58.320            | 1,40           | 6,60           |
| 5.000        | 1.897       | 0,127    | 225         | 472.768           | 113,60         | 155,00         |

**Tabela 2.** Métricas estruturais e tempos médios de CPU por escala de vértices.

Observa-se que, em todas as escalas testadas, a razão *E* / (3*V* − 6) manteve-se substancialmente inferior a 1,0 (atingindo 0,127 para *V* = 5.000), fazendo com que a desigualdade de Euler classificasse todos os cenários como inconclusivos. Contudo, o teste geométrico de interseção revelou que, a partir de *V* = 1.000 (*E* = 186), surgem 7 cruzamentos de rotas, saltando para 225 cruzamentos em *V* = 5.000 (*E* = 1.897). Esse comportamento comprova na prática a limitação teórica prevista na Seção 3.5: satisfazer a condição de Euler não garante ausência de interseções na implantação geográfica real das antenas.

Quanto ao desempenho computacional, o crescimento do número de arestas evidencia o impacto do custo quadrático *O*(*E*²) da detecção de cruzamentos: enquanto para *V* = 1.000 a etapa geométrica consome em média 1,40 ms, para *V* = 5.000 ela salta para 113,60 ms, representando mais de 73% do tempo total de CPU (155,00 ms). Em termos espaciais, a lista de adjacência consumiu apenas 472.768 bytes (cerca de 461,7 KiB) para 5.000 vértices, ao passo que a matriz de adjacência cresce quadraticamente até atingir a barreira de aproximadamente 4 GiB na escala completa de 62.604 registros.

## 5. Conclusão

A Fase I demonstrou a viabilidade de modelar uma base real de telecomunicações com dezenas de milhares de antenas em linguagem C pura, combinando análise topológica via desigualdade de Euler e verificação geométrica de segmentos. Os resultados evidenciaram que, embora o grafo resultante seja esparso e satisfaça a desigualdade *E* ≤ 3*V* − 6, a concentração geográfica das torres gera dezenas a centenas de cruzamentos de rotas, exigindo análise geométrica dedicada e exportação visual (via Graphviz DOT) para orientar decisões de isolamento de cabos.

Além disso, os *benchmarks* comprovaram os limites práticos dos algoritmos de ordem quadrática: a matriz de adjacência torna-se proibitiva em memória para o conjunto completo (62.604 vértices), enquanto o teste de interseção *O*(*E*²) domina o tempo de CPU conforme a densidade local de conexões aumenta. Como evolução natural na Fase II, o modelo incorporará pesos geodésicos reais nas arestas para abordar problemas de otimização polinomial e NP-difícil.

## Referências

Cormen, T. H., Leiserson, C. E., Rivest, R. L. and Stein, C. (2009) "Introduction to Algorithms", MIT Press, 3rd edition.

Knuth, D. E. (1998) "The Art of Computer Programming, Volume 3: Sorting and Searching", Addison-Wesley Professional, 2nd edition.

Sedgewick, R. and Wayne, K. (2011) "Algorithms", Addison-Wesley Professional, 4th edition.

Unwired Labs (2026) "OpenCelliD: Open Database of Cell Towers", https://opencellid.org/.
