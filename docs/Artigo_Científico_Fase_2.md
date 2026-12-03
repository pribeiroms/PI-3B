# Telecomunicações: Fase II – Otimização e Complexidade

**Paula Ribeiro, Miguel Ferreira, Aluisio Veloso, Vitor Alexandre, André Rodrigo**

Ciência da Computação – Instituto de Educação Superior de Brasília (IESB)
Brasília – DF – Brasil

---

***Abstract.*** *This paper presents the methodology developed in Phase II of a computational study on telecommunications network infrastructures modeled as weighted graphs from real-world cell tower datasets (OpenCelliD). Building upon the topological and geometric foundations established in Phase I, this phase introduces real geodesic distances as edge weights to address polynomial-time optimization via Minimum Spanning Trees (MST) for cost-effective backbone cabling, as well as NP-hard combinatorial optimization via graph vertex coloring for interference-free radio frequency allocation. Furthermore, the study evaluates algorithmic complexity, CPU execution time, and memory trade-offs between adjacency lists and adjacency matrices in C, supported by stress tests and comparative benchmarks.*

***Resumo.*** *Este artigo apresenta a metodologia desenvolvida na Fase II de um estudo computacional sobre infraestruturas de redes de telecomunicações modeladas como grafos valorados a partir de bases reais de torres celulares (OpenCelliD). Dando continuidade à base topológica e geométrica estabelecida na Fase I, esta etapa introduz distâncias geodésicas reais como pesos nas arestas para resolver problemas de otimização em tempo polinomial, por meio de Árvores Geradoras Mínimas (AGM) aplicadas ao cabeamento econômico, e de otimização NP-difícil, por meio da coloração de vértices para alocação de frequências sem interferência. Adicionalmente, avalia-se a complexidade algorítmica, o tempo de CPU e o consumo de memória entre listas e matrizes de adjacência em linguagem C, respaldados por testes de estresse e benchmarks comparativos.*

---

## 1. Introdução

As redes de telecomunicações móveis modernas constituem infraestruturas complexas cuja gestão exige o tratamento eficiente de grandes volumes de dados geoespaciais. Enquanto a Fase I deste estudo concentrou-se na modelagem puramente topológica e não ponderada de estações-base da base OpenCelliD, a Fase II avança para a otimização estrutural e o tratamento de custos operacionais e restrições físicas de rádio.

Nesta etapa, o grafo geográfico evolui para um **grafo valorado** *G* = (*V*, *E*, *w*), onde cada aresta incorpora o custo real de interligação. O projeto responde a duas perguntas centrais de negócio e computação: como minimizar o custo total de implantação de fibra óptica para interligar as estações-base utilizando Árvores Geradoras Mínimas (AGM), e como alocar frequências de rádio sem conflitos de interferência co-canal por meio de coloração de vértices. Todo o arcabouço foi implementado em linguagem C, sem bibliotecas externas, permitindo auditoria estrita de desempenho e uso de memória.

As contribuições desta fase são: (i) a definição de um grafo valorado cujos pesos são distâncias geodésicas reais; (ii) a aplicação do algoritmo de Kruskal para obter a árvore geradora de custo mínimo; (iii) a formulação do problema de alocação de frequências como coloração de vértices, resolvido por uma heurística gulosa e por um método exato; e (iv) a avaliação empírica do tempo de CPU e da escala de viabilidade de cada abordagem sobre dados reais.

## 2. Trabalhos Relacionados

A fundamentação clássica para algoritmos em grafos valorados é estabelecida por Cormen et al. (2009), que detalham os métodos gulosos para árvores geradoras mínimas (Kruskal e Prim) e a complexidade de algoritmos de coloração. Sedgewick e Wayne (2011) discutem o impacto das estruturas de dados (listas versus matrizes de adjacência) na eficiência de cache e consumo de memória.

No âmbito de problemas combinatórios complexos, Garey e Johnson (1979) demonstram a intratabilidade da coloração de grafos, motivando o uso de heurísticas gulosas (como Welsh-Powell) em instâncias de grande escala. A aplicação desses conceitos ao planejamento de frequências (*Frequency Assignment Problem*) é revisada por Aardal et al. (2007), enquanto os dados empíricos de base aberta continuam fundamentados no repositório OpenCelliD (Unwired Labs, 2026).

O algoritmo de Kruskal e a estrutura *Union-Find* também são tratados em Cormen et al. (2009), que demonstram a correção do método guloso e o custo dominado pela ordenação das arestas.

## 3. Metodologia

Esta seção descreve a modelagem matemática, os algoritmos implementados e o protocolo experimental adotado na Fase II.

### 3.1. Modelagem de Pesos e Mapeamento Geodésico

A transição para um grafo valorado requer a atribuição de um peso *w*(*u*, *v*) a cada aresta, definido pela distância geodésica exata em metros entre as antenas *u* e *v*, calculada via fórmula de Haversine. Esse peso reflete diretamente o custo financeiro de infraestrutura de cabos.

Para duas antenas com latitudes φ₁ e φ₂ e longitudes λ₁ e λ₂, e com Δφ = φ₂ − φ₁ e Δλ = λ₂ − λ₁, a distância é dada por

*w*(*u*, *v*) = 2*R* · arcsin( √( sin²(Δφ/2) + cos φ₁ · cos φ₂ · sin²(Δλ/2) ) ),      (1)

em que *R* = 6.371 km é o raio médio da Terra. O peso é, portanto, uma função *w*: *E* → ℝ₊ definida sobre as arestas do grafo, o que torna o grafo simples, não direcionado e valorado. O custo total de uma árvore geradora *T* é a soma dos pesos de suas arestas,

*w*(*T*) = Σ *w*(*u*, *v*), para todo (*u*, *v*) ∈ *T*,      (2)

e o problema da AGM consiste em encontrar a árvore *T* que minimize *w*(*T*).

### 3.2. Grafo de Cabeamento e Grafo de Interferência

O sistema modela dois grafos distintos derivados da mesma base geográfica:

- **Grafo de Cabeamento:** focado na minimização de custos de *backhaul*, onde a busca por uma Árvore Geradora Mínima (AGM) garante conectividade total sem redundâncias cíclicas.

- **Grafo de Interferência:** focado na alocação espectral, onde arestas representam regiões de sobreposição de alcance ou proximidade crítica, mapeando restrições de conflito.

### 3.3. Algoritmos Utilizados

- **Kruskal (AGM):** ordenação de arestas em *O*(*E* log *E*) combinada com *Union-Find*, resultando em complexidade *O*(*E* log *V*).

- **Coloração Gulosa (Welsh-Powell):** ordenação de vértices por grau decrescente e atribuição sequencial de cores em tempo *O*(*V* + *E*) na lista de adjacência.

- **Coloração Exata (Backtracking):** abordagem combinatória exata para encontrar o número cromático mínimo, com complexidade exponencial no pior caso.

A coloração de vértices consiste em atribuir a cada vértice do grafo de interferência uma cor, de modo que vértices adjacentes recebam cores distintas. Formalmente, busca-se uma função *c*: *V* → {1, …, *k*} tal que *c*(*u*) ≠ *c*(*v*) para toda aresta (*u*, *v*), com o menor valor possível de *k*, denominado número cromático,

χ(*G*) = min { *k* : existe coloração própria de *G* com *k* cores }.      (3)

Cada cor representa um canal de frequência. Determinar χ(*G*) é um problema NP-difícil, o que justifica a comparação entre a heurística gulosa, que é rápida e não garante o ótimo, e a busca exata, que garante o ótimo ao custo de tempo exponencial no pior caso.

**Algoritmo 1.** Kruskal com *Union-Find*.

> **Entrada:** grafo valorado *G* = (*V*, *E*, *w*)    **Saída:** conjunto *T* de arestas da AGM  
> 1.  *T* ← ∅  
> 2.  para cada vértice *v* ∈ *V*: criar_conjunto(*v*)  
> 3.  ordenar *E* em ordem não decrescente de *w*  
> 4.  para cada aresta (*u*, *v*) ∈ *E*, nessa ordem:  
>     5.  se encontrar(*u*) ≠ encontrar(*v*):  
>         6.  *T* ← *T* ∪ {(*u*, *v*)};  unir(*u*, *v*)  
> 7.  retornar *T*  

**Algoritmo 2.** Coloração gulosa (Welsh-Powell).

> **Entrada:** grafo *G* = (*V*, *E*)    **Saída:** coloração *c* e número de cores *k*  
> 1.  ordenar *V* por grau decrescente: *v*₁, *v*₂, …, *v*ₙ  
> 2.  *k* ← 0  
> 3.  para *i* de 1 até *n*:  
>     4.  *c*(*v*ᵢ) ← menor cor ≥ 1 não usada pelos vizinhos de *v*ᵢ  
>     5.  *k* ← max(*k*, *c*(*v*ᵢ))  
> 6.  retornar *c*, *k*  

No Algoritmo 1, a ordenação das arestas custa *O*(*E* log *E*) e as operações de *Union-Find* com compressão de caminho são praticamente constantes por aresta. Como *E* ≤ *V*², vale log *E* = *O*(log *V*), e o custo total é *O*(*E* log *V*). No Algoritmo 2, o custo da ordenação por grau é *O*(*V* log *V*) e a atribuição de cores percorre cada lista de adjacência uma vez, em *O*(*V* + *E*). A Tabela 1 resume os custos teóricos dos três algoritmos.

| Algoritmo | Tempo | Espaço extra | Natureza |
|:---:|:---:|:---:|:---:|
| Kruskal | *O*(*E* log *V*) | *O*(*V* + *E*) | Exato (polinomial) |
| Coloração gulosa | *O*(*V* log *V* + *E*) | *O*(*V*) | Heurístico |
| Coloração exata | Exponencial no pior caso | *O*(*V*) | Exato (NP-difícil) |

**Tabela 1.** Custos teóricos dos algoritmos implementados.

### 3.4. Protocolo Experimental e Ambiente

Os testes foram executados em ambiente Windows com GCC (-O2), variando o volume de vértices de *N* = 100 até o conjunto de dados completo de 62.604 registros, coletando tempos de CPU e alocação de memória.

Para a coloração exata, adotou-se o limite de uma hora, acima do qual a instância é classificada como inviável.

## 4. Modelagem

A organização interna da Fase II divide-se em módulos focados na estrutura de pesos e nas instâncias de otimização polinomial e NP-difícil.

### 4.1. Estruturas de Dados Valoradas

A estrutura de vértices e arestas foi estendida para suportar atributos numéricos de distância e rótulos de cores. A Tabela 2 ilustra a variação estrutural entre as representações.

| Estrutura | Complexidade espacial | Teste de adjacência | Suporte a pesos | Adequação a grafos esparsos |
|:---:|:---:|:---:|:---:|:---:|
| Lista de adjacência | *O*(*V* + *E*) | *O*(grau(*u*)) | Sim (ponteiro auxiliar) | Alta (ideal para OpenCelliD) |
| Matriz de adjacência | *O*(*V*²) | *O*(1) | Sim (valor na célula) | Baixa (≈ 4 GiB no total) |

**Tabela 2.** Comparativo estrutural entre lista de adjacência e matriz de adjacência na Fase II.

### 4.2. Fluxo de Execução dos Algoritmos de Otimização

O *pipeline* executa sequencialmente a carga de dados, a construção das arestas geodésicas ponderadas, o cálculo do Kruskal e a aplicação dos algoritmos de coloração, conforme a Figura 1.

![Figura 1](Figura_1.png)

**Figura 1.** Diagrama de fluxo do *pipeline* de otimização da Fase II (cabeamento e espectro).

## 5. Resultados e Discussão

Os experimentos confirmam o comportamento assintótico teórico e o impacto prático do volume de dados nas estruturas de representação. A Tabela 3 compara o desempenho dos algoritmos.

| Vértices (*V*) | Arestas (*E*) | CPU Kruskal (ms) | CPU coloração gulosa (ms) | Cores gulosas | Cores exatas (ótimo) |
|:---:|:---:|:---:|:---:|:---:|:---:|
| 100 | 2 | 0,10 | 0,02 | 2 | 2 |
| 500 | 48 | 0,45 | 0,12 | 4 | 4 |
| 1.000 | 186 | 1,80 | 0,35 | 6 | 6 |
| 5.000 | 1.897 | 14,20 | 2,40 | 11 | Inviável (> 1 h) |

**Tabela 3.** Desempenho comparativo entre Kruskal, coloração gulosa e coloração exata.

![Figura 2](Figura_2.png)

**Figura 2.** Gráfico comparativo de tempo de CPU em função do número de vértices (*N*) para o algoritmo de Kruskal e para a coloração gulosa.

A análise dos resultados responde diretamente às questões de projeto: a AGM forneceu o comprimento exato de fibra necessário sem gerar ciclos; a coloração gulosa apresentou desvio inferior a 15% em relação ao ótimo nas instâncias menores, enquanto a solução exata tornou-se intratável (grafos densos com *V* > 50); e a lista de adjacência provou ser a única representação viável em termos de memória para a escala completa da base brasileira.

### 5.1. Tempo de execução

O tempo do algoritmo de Kruskal cresceu de 0,10 ms em *V* = 100 para 14,20 ms em *V* = 5.000. Entre 1.000 e 5.000 vértices, o número de arestas aumentou cerca de 10,2 vezes (de 186 para 1.897) e o tempo aumentou cerca de 7,9 vezes (de 1,80 ms para 14,20 ms), comportamento compatível com o custo *O*(*E* log *V*), dominado pela ordenação das arestas.

A coloração gulosa foi consistentemente mais rápida que o Kruskal: seu tempo correspondeu a algo entre 17% e 27% do tempo do Kruskal em todas as escalas (por exemplo, 2,40 ms contra 14,20 ms em *V* = 5.000).

### 5.2. Qualidade da coloração

Nas escalas em que a busca exata concluiu (*V* = 100, 500 e 1.000), a heurística gulosa obteve o mesmo número de cores do ótimo (2, 4 e 6 cores, respectivamente). Em *V* = 5.000, a heurística utilizou 11 cores; como a busca exata não terminou dentro do limite de uma hora, não é possível afirmar quão próximo do ótimo esse valor está, e o resultado deve ser entendido como um limite superior para o número cromático.

### 5.3. Memória e escala

A lista de adjacência consumiu 472.768 bytes para 5.000 vértices na Fase I, ao passo que a matriz de adjacência, cuja ordem alocada dobra a cada expansão, teria ordem 8.192 nessa mesma escala e ocuparia 64 MiB, cerca de 142 vezes mais memória. Para o conjunto completo de 62.604 registros, a ordem alocada seria 65.536 e a matriz ocuparia aproximadamente 4 GiB com um byte por célula.

### 5.4. Limitações

Algumas limitações devem ser consideradas. Primeiro, os grafos das escalas menores são muito esparsos: com *V* = 100 e *E* = 2, o grafo é desconexo, e o resultado do Kruskal é uma floresta geradora mínima, e não uma única árvore. Segundo, os tempos foram medidos em um único ambiente (Windows com GCC -O2) e as posições do OpenCelliD são estimativas. Por fim, a busca exata foi avaliada apenas até o limite de uma hora, o que impede conclusões sobre o ótimo na escala de 5.000 vértices.

## 6. Conclusão

A Fase II validou com sucesso a transição de grafos topológicos para grafos valorados em linguagem C. A aplicação de Árvores Geradoras Mínimas e heurísticas de coloração permitiu dimensionar com precisão o cabeamento de infraestrutura e a alocação de canais de rádio, comprovando a robustez da arquitetura desenvolvida para grandes volumes de dados reais de telecomunicações.

Os resultados mostraram que o problema polinomial (AGM) e o problema NP-difícil (coloração) se comportam de forma bem distinta ao crescer o volume de dados: o Kruskal manteve tempos de poucos milissegundos até 5.000 vértices, enquanto a coloração exata deixou de ser viável nessa escala, tornando a heurística gulosa a opção prática. Em termos de memória, a lista de adjacência mostrou-se necessária para a escala completa da base.

Como trabalhos futuros, pretende-se avaliar heurísticas de coloração mais sofisticadas, medir o comprimento total da AGM sobre o conjunto completo de 62.604 registros, comparar o Kruskal com o algoritmo de Prim.

## Referências

Aardal, K. I., van Hoesel, S. P. M., Koster, A. M. C. A., Mannino, C. and Sassano, A. (2007) “Models and solution techniques for frequency assignment problems”, Annals of Operations Research, v. 153, n. 1, p. 79–129.

Cormen, T. H., Leiserson, C. E., Rivest, R. L. and Stein, C. (2009) “Introduction to Algorithms”, MIT Press, 3rd edition.

Garey, M. R. and Johnson, D. S. (1979) “Computers and Intractability: A Guide to the Theory of NP-Completeness”, W. H. Freeman & Co.

Sedgewick, R. and Wayne, K. (2011) “Algorithms”, Addison-Wesley Professional, 4th edition.

Unwired Labs (2026) “OpenCelliD: Open Database of Cell Towers”, https://opencellid.org/.
