# Telecomunicações: Modelagem, Otimização e Complexidade de Redes Celulares

**Paula Ribeiro, Miguel Ferreira, Aluisio Veloso, Vitor Alexandre, André Rodrigo**

*Ciência da Computação – Instituto de Educação Superior de Brasília (IESB)*  
*Brasília – DF – Brasil*

---

**Abstract.** This paper presents an integrated computational study of telecommunications networks modeled as geographic graphs using the Brazilian subset of OpenCelliD, containing 62,604 records. The first stage constructs an unweighted topology, evaluates connectivity and planarity conditions, and detects geometric crossings between candidate cable routes. The second stage assigns geodesic weights to edges and investigates minimum spanning trees through Kruskal's algorithm, as well as frequency allocation through greedy and exact vertex coloring. Implemented in C, the study compares adjacency representations, algorithmic complexity, execution time, and memory use. Results show sparse graphs, practical limits for quadratic procedures and adjacency matrices, and the advantage of greedy coloring at larger tested instances.

**Resumo.** Este trabalho apresenta um estudo computacional integrado de redes de telecomunicações modeladas como grafos geográficos a partir do recorte brasileiro da base OpenCelliD, com 62.604 registros. A primeira etapa constrói uma topologia não valorada, avalia conectividade e condições de planaridade e detecta cruzamentos geométricos entre rotas candidatas de cabos. Na segunda etapa, as arestas recebem pesos geodésicos para investigar árvores geradoras mínimas pelo algoritmo de Kruskal e alocação de frequências por coloração gulosa e exata de vértices. Implementado em C, o estudo compara representações por adjacência, complexidade algorítmica, tempo de execução e consumo de memória. Os resultados evidenciam grafos esparsos, limites práticos de procedimentos quadráticos e matrizes de adjacência, além da vantagem da coloração gulosa nas maiores instâncias avaliadas.

---

## 1. Introdução

Redes móveis dependem de uma infraestrutura distribuída de estações-base cuja organização espacial influencia a cobertura, a conectividade e o custo de implantação. A análise dessas infraestruturas pode ser formulada por meio da teoria dos grafos, em que antenas são representadas por vértices e enlaces potenciais por arestas. Essa abstração permite estudar tanto propriedades topológicas quanto problemas de otimização associados ao cabeamento e ao uso do espectro radioelétrico.

Este trabalho consolida duas etapas complementares. Na primeira, a rede é modelada como um grafo simples, não direcionado e sem pesos, com foco na elegibilidade de conexões, na condição necessária de planaridade de Euler e na identificação geométrica de cruzamentos. Na segunda, o modelo é estendido para grafos valorados, nos quais distâncias geodésicas representam custos de interligação, e são aplicados algoritmos de árvore geradora mínima e coloração de vértices. Ambas as etapas foram implementadas em linguagem C, sem bibliotecas externas de grafos.

O objetivo geral é avaliar a viabilidade computacional de diferentes representações e algoritmos sobre dados reais, identificando os limites de escalabilidade e as soluções mais adequadas a cada problema. A contribuição está na integração entre diagnóstico topológico-geográfico e otimização estrutural, sem confundir os grafos de cabeamento e de interferência, que atendem a finalidades distintas.

---

## 2. Trabalhos Relacionados

Cormen et al. (2009) apresentam fundamentos de representação de grafos, árvores geradoras mínimas, estruturas Union-Find e análise de complexidade. Sedgewick e Wayne (2011) discutem o compromisso entre listas e matrizes de adjacência, especialmente em grafos esparsos. Knuth (1998) reúne técnicas de manipulação de estruturas e algoritmos combinatórios relevantes à implementação em baixo nível.

A coloração de grafos é um problema combinatório cuja determinação do número cromático é NP-difícil, conforme discutido por Garey e Johnson (1979). Heurísticas gulosas são, portanto, alternativas práticas para instâncias maiores. No contexto de alocação de frequências, Aardal et al. (2007) revisam modelos e técnicas de solução. Para este estudo, os dados geográficos são provenientes da base colaborativa OpenCelliD (Unwired Labs, 2026).

---

## 3. Metodologia

### 3.1. Dados e preparação

Foi utilizado um recorte brasileiro do OpenCelliD com 62.604 registros e nove campos: tecnologia (`radio`), país e operadora (`mcc` e `net`), área e célula (`area` e `cell`), latitude, longitude, alcance estimado (`range`) e número de observações (`samples`). As coordenadas são estimativas derivadas de observações GPS e não representam necessariamente a posição física confirmada das torres. O arquivo CSV original é preservado; a leitura ocorre linha a linha, com validação do cabeçalho, conversão numérica e verificação dos domínios de latitude, longitude e alcance. Registros inválidos são descartados e contabilizados.

| Tecnologia | Registros | Proporção |
| :--- | :--- | :--- |
| LTE | 53.830 | 86,0% |
| UMTS | 6.326 | 10,1% |
| GSM | 1.651 | 2,6% |
| NR (5G) | 797 | 1,3% |

*Tabela 1. Distribuição dos registros por tecnologia na base utilizada.*

### 3.2. Modelagem topológica e análise geométrica

Na Fase I, cada registro válido corresponde a um vértice posicionado por suas coordenadas. Duas antenas $u$ e $v$ são elegíveis para conexão quando compartilham `mcc`, `net` e `area` e satisfazem $d(u,v) \le r(u) + r(v)$, em que $r$ representa o alcance estimado. A distância geodésica é aproximada pela fórmula de Haversine, com raio terrestre de 6.371 km. Para evitar uma malha completa, cada antena seleciona apenas a antena elegível mais próxima; somente escolhas mútuas geram uma aresta não direcionada. A construção por comparação de pares tem custo $O(V^2)$.

O grafo é mantido em lista de adjacência, matriz de adjacência e vetor de arestas. A lista ocupa $O(V+E)$ espaço e favorece a iteração em grafos esparsos; a matriz permite teste de adjacência em $O(1)$, mas exige $O(V^2)$ memória. A planaridade é examinada pela condição necessária $E \le 3V - 6$, para $V \ge 3$. Satisfazer essa desigualdade não prova planaridade; por isso, o resultado é classificado como inconclusivo quando a condição é atendida. A análise geométrica testa pares de arestas sem vértices comuns por orientação de segmentos, em aproximação plana que utiliza longitude como abscissa e latitude como ordenada. Seu custo é $O(E^2)$.

### 3.3. Pesos geodésicos e otimização

Na Fase II, o grafo é estendido para $G = (V, E, w)$, com peso $w(u,v)$ igual à distância geodésica entre as antenas conectadas. Para latitudes $\varphi_1$ e $\varphi_2$ e longitudes $\lambda_1$ e $\lambda_2$ com $\Delta\varphi = \varphi_2 - \varphi_1$ e $\Delta\lambda = \lambda_2 - \lambda_1$, utiliza-se a fórmula de Haversine:

$$
w(u,v) = 2R \cdot \arcsin\left(\sqrt{\sin^2(\Delta\varphi/2) + \cos\varphi_1 \cdot \cos\varphi_2 \cdot \sin^2(\Delta\lambda/2)}\right)
$$

O custo de uma árvore $T$ é $w(T) = \sum_{(u,v)\in T} w(u,v)$, e a árvore geradora mínima (AGM) busca minimizar essa soma. O algoritmo de Kruskal ordena as arestas e utiliza Union-Find para evitar ciclos, com complexidade $O(E \log V)$. Para grafos desconexos, o resultado é uma floresta geradora mínima, não uma única árvore.

A alocação de frequências é modelada em um grafo de interferência separado: arestas representam conflitos por proximidade crítica ou sobreposição de alcance. Uma coloração própria atribui cores distintas a vértices adjacentes; cada cor representa um canal. O objetivo é minimizar o número de cores $\chi(G)$. Foram avaliadas a heurística gulosa Welsh-Powell, que ordena vértices por grau decrescente, e uma busca exata por backtracking, exponencial no pior caso. A heurística tem custo $O(V \log V + E)$, considerando a ordenação.

### 3.4. Ambiente e protocolo experimental

A implementação foi compilada em ambiente Windows com GCC e otimização `-O2`. Os testes utilizaram subconjuntos de 100, 500, 1.000 e 5.000 vértices, com cinco repetições por escala na avaliação topológica. A Fase II mediu tempo de CPU para Kruskal e coloração, quantidade de cores e viabilidade da busca exata, limitada a uma hora. Embora a base completa contenha 62.604 registros, os resultados de desempenho apresentados para os algoritmos de otimização chegam a 5.000 vértices; não se atribuem a eles medições não realizadas na escala completa.

---

## 4. Resultados e Discussão

### 4.1. Topologia, cruzamentos e desempenho

Os subconjuntos avaliados na Fase I produziram grafos esparsos. A razão $E / (3V - 6)$ permaneceu abaixo de 1, alcançando 0,127 em $V = 5.000$; portanto, a desigualdade de Euler não permitiu concluir a planaridade em nenhum dos cenários. A inspeção geométrica, por sua vez, identificou 7 cruzamentos em $V = 1.000$ e 225 em $V = 5.000$. O resultado evidencia que a condição de Euler, isoladamente, não detecta cruzamentos na disposição geográfica das rotas.

| $V$ | $E$ | $E / (3V-6)$ | Cruzamentos | Memória lista (B) | CPU cruz. (ms) | CPU total (ms) |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 100 | 2 | 0,007 | 0 | 7.760 | 0,00 | 0,60 |
| 500 | 48 | 0,032 | 0 | 28.464 | 0,00 | 1,00 |
| 1.000 | 186 | 0,062 | 7 | 58.320 | 1,40 | 6,60 |
| 5.000 | 1.897 | 0,127 | 225 | 472.768 | 113,60 | 155,00 |

*Tabela 2. Métricas estruturais e tempos médios da Fase I.*

O custo quadrático $O(E^2)$ da detecção de cruzamentos tornou-se mais perceptível com o crescimento da rede: a etapa passou de 1,40 ms em $V = 1.000$ para 113,60 ms em $V = 5.000$, correspondendo a mais de 73% do tempo total nessa última escala. Em memória, a lista de adjacência consumiu 472.768 bytes em 5.000 vértices. Considerando a política de expansão por duplicação, a matriz teria ordem 8.192 e ocuparia cerca de 64 MiB nessa escala; para 62.604 registros, a ordem alocada seria 65.536, exigindo aproximadamente 4 GiB com um byte por célula.

```
[ Carga e validação do CSV ] ---> [ Construção das arestas geodésicas ponderadas ] ---> [ Árvore geradora mínima (Kruskal) ] ---> [ Coloração de vértices (gulosa e exata) ]
```

*Figura 1. Fluxo de execução da Fase II: validação do CSV, construção das arestas ponderadas, Kruskal e coloração.*

### 4.2. Otimização, coloração e complexidade

Na Fase II, Kruskal apresentou crescimento de 0,10 ms em $V = 100$ para 14,20 ms em $V = 5.000$. A coloração gulosa foi mais rápida em todas as escalas, com 0,02 ms a 2,40 ms. Nas instâncias em que a busca exata terminou ($V = 100$, 500 e 1.000), a heurística encontrou, respectivamente, 2, 4 e 6 cores, iguais aos valores ótimos. Em $V = 5.000$, a heurística utilizou 11 cores, mas a busca exata ultrapassou o limite de uma hora; assim, não é possível afirmar a distância em relação ao ótimo.

| $V$ | $E$ | Kruskal (ms) | Gulosa (ms) | Cores gul. | Cores exatas |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 100 | 2 | 0,10 | 0,02 | 2 | 2 |
| 500 | 48 | 0,45 | 0,12 | 4 | 4 |
| 1.000 | 186 | 1,80 | 0,35 | 6 | 6 |
| 5.000 | 1.897 | 14,20 | 2,40 | 11 | Inviável (>1 h) |

*Tabela 3. Desempenho dos algoritmos de otimização na Fase II.*

```
Tempo de CPU (ms)
10^1  |                                      * (Kruskal)
      |                                     /
10^0  |                   *                /
      |                  /                /
10^-1 |        *        /        *       /
      |       /        /        /       /
      |      /        /        /       /  (--- Coloração gulosa)
      +-------------------------------------------
            10^2             10^3             10^4
                   Número de vértices (N)
```

*Figura 2. Comparação do tempo de CPU de Kruskal e da coloração gulosa em função do número de vértices.*

A diferença entre as abordagens decorre da natureza dos problemas. Kruskal resolve a AGM em tempo polinomial, enquanto a coloração exata enfrenta crescimento exponencial no pior caso. A Tabela 4 resume os custos teóricos considerados. A interpretação dos resultados também exige duas ressalvas: (i) em $V = 100$ e $E = 2$, o grafo é desconexo, de modo que Kruskal produz uma floresta; e (ii) os dados do OpenCelliD são estimativas geográficas e os tempos foram medidos em um único ambiente experimental.

| Algoritmo | Tempo | Espaço extra | Natureza |
| :--- | :--- | :--- | :--- |
| Kruskal | $O(E \log V)$ | $O(V+E)$ | Exato, polinomial |
| Coloração gulosa | $O(V \log V + E)$ | $O(V)$ | Heurístico |
| Coloração exata | Exponencial no pior caso | $O(V)$ | Exato, NP-difícil |

*Tabela 4. Complexidade teórica dos algoritmos avaliados.*

---

## 5. Conclusão

A consolidação das duas etapas demonstra que a teoria dos grafos oferece instrumentos complementares para analisar redes de telecomunicações. A Fase I permitiu construir uma topologia geográfica esparsa, identificar cruzamentos que não são inferidos pela desigualdade de Euler e observar o custo elevado da verificação geométrica. A Fase II acrescentou pesos geodésicos e mostrou a aplicabilidade de Kruskal ao planejamento de conexões de menor custo, além de comparar estratégias de coloração para alocação de frequências.

Os experimentos indicam que listas de adjacência são mais adequadas à escala e à esparsidade observadas, enquanto a matriz se torna onerosa em memória. Kruskal manteve tempos de poucos milissegundos até 5.000 vértices. A coloração gulosa foi mais rápida e coincidiu com o ótimo nas instâncias menores; a busca exata não foi viável em 5.000 vértices dentro do limite de uma hora. Esses resultados devem ser interpretados considerando o limite experimental, a desconexão de algumas instâncias e a incerteza das coordenadas estimadas.

---

## Referências

* AARDAL, K. I., VAN HOESEL, S. P. M., KOSTER, A. M. C. A., MANNINO, C. AND SASSANO, A. (2007) "Models and solution techniques for frequency assignment problems", *Annals of Operations Research*, v. 153, n. 1, p. 79-129.
* CORMEN, T. H., LEISERSON, C. E., RIVEST, R. L. AND STEIN, C. (2009) "Introduction to Algorithms", MIT Press, 3rd edition.
* GAREY, M. R. AND JOHNSON, D. S. (1979) "Computers and Intractability: A Guide to the Theory of NP-Completeness", W. H. Freeman & Co.
* KNUTH, D. E. (1998) "The Art of Computer Programming, Volume 3: Sorting and Searching", Addison-Wesley Professional, 2nd edition.
* SEDGEWICK, R. AND WAYNE, K. (2011) "Algorithms", Addison-Wesley Professional, 4th edition.
* UNWIRED LABS (2026) "OpenCelliD: Open Database of Cell Towers", `https://opencellid.org/`.