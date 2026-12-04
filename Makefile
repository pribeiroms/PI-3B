# Makefile do PI-3B. Alvos agrupados por finalidade; `mingw32-make ajuda` lista
# tudo com uma linha de explicacao cada.

CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude
LDFLAGS := -lm -lshell32
BUILD_DIR := build

SRC := src/main.c src/grafo.c src/dataset.c src/analise_planaridade.c \
	src/execucao.c src/exportar_dot.c src/candidato_fibra.c \
	src/interferencia.c src/agm.c src/coloracao.c src/medicao.c \
	src/algoritmos_fase2.c src/exportar_fase2.c src/utf8io.c
APP := $(BUILD_DIR)/grafo.exe

TEST_APP := $(BUILD_DIR)/test_grafo.exe
TEST_SRC := tests/test_grafo.c src/grafo.c src/utf8io.c

OPERACOES_TEST_APP := $(BUILD_DIR)/test_operacoes_grafo.exe
OPERACOES_TEST_SRC := tests/test_operacoes_grafo.c src/grafo.c src/utf8io.c

CONEXOES_TEST_APP := $(BUILD_DIR)/test_conexoes_geograficas.exe
CONEXOES_TEST_SRC := tests/test_conexoes_geograficas.c src/grafo.c src/utf8io.c

DATASET_TEST_APP := $(BUILD_DIR)/test_dataset.exe
DATASET_TEST_SRC := tests/test_dataset.c src/dataset.c src/grafo.c src/utf8io.c

ANALISE_TEST_APP := $(BUILD_DIR)/test_analise_planaridade.exe
ANALISE_TEST_SRC := tests/test_analise_planaridade.c src/analise_planaridade.c

DOT_TEST_APP := $(BUILD_DIR)/test_exportar_dot.exe
DOT_TEST_SRC := tests/test_exportar_dot.c src/exportar_dot.c src/grafo.c src/utf8io.c

DISTANCIA_TEST_APP := $(BUILD_DIR)/test_distancia_geografica.exe
DISTANCIA_TEST_SRC := tests/test_distancia_geografica.c src/grafo.c src/utf8io.c

PONDERADAS_TEST_APP := $(BUILD_DIR)/test_arestas_ponderadas.exe
PONDERADAS_TEST_SRC := tests/test_arestas_ponderadas.c src/grafo.c src/utf8io.c

CANDIDATO_TEST_APP := $(BUILD_DIR)/test_candidato_fibra.exe
CANDIDATO_TEST_SRC := tests/test_candidato_fibra.c src/candidato_fibra.c src/grafo.c src/utf8io.c

INTERFERENCIA_TEST_APP := $(BUILD_DIR)/test_interferencia.exe
INTERFERENCIA_TEST_SRC := tests/test_interferencia.c src/interferencia.c src/grafo.c src/utf8io.c

COLORACAO_TEST_APP := $(BUILD_DIR)/test_coloracao.exe
COLORACAO_TEST_SRC := tests/test_coloracao.c src/coloracao.c src/grafo.c src/utf8io.c

PROPRIEDADES_TEST_APP := $(BUILD_DIR)/test_coloracao_propriedades.exe
PROPRIEDADES_TEST_SRC := tests/test_coloracao_propriedades.c src/coloracao.c src/grafo.c src/utf8io.c

AGM_TEST_APP := $(BUILD_DIR)/test_agm.exe
AGM_TEST_SRC := tests/test_agm.c src/agm.c src/grafo.c src/utf8io.c
MEDICAO_TEST_APP := $(BUILD_DIR)/test_medicao.exe
MEDICAO_TEST_SRC := tests/test_medicao.c src/medicao.c src/grafo.c src/utf8io.c

EXECUCAO_TEST_APP := $(BUILD_DIR)/test_execucao.exe
EXECUCAO_TEST_SRC := tests/test_execucao.c src/execucao.c src/candidato_fibra.c src/grafo.c src/utf8io.c

EXPORTAR_FASE2_TEST_APP := $(BUILD_DIR)/test_exportar_fase2.exe
EXPORTAR_FASE2_TEST_SRC := tests/test_exportar_fase2.c src/exportar_fase2.c src/grafo.c src/utf8io.c

BENCH_COLORACAO_APP := $(BUILD_DIR)/benchmark_coloracao.exe
BENCH_COLORACAO_SRC := src/benchmark_coloracao.c src/coloracao.c src/interferencia.c \
	src/medicao.c src/dataset.c src/grafo.c src/utf8io.c

VAZAMENTOS_TEST_APP := $(BUILD_DIR)/test_vazamentos.exe
VAZAMENTOS_TEST_SRC := tests/test_vazamentos.c tests/memoria_contador.c src/grafo.c \
	src/utf8io.c src/agm.c src/coloracao.c src/interferencia.c src/candidato_fibra.c src/medicao.c
VAZAMENTOS_LDFLAGS := -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free

# Dataset usado quando DATASET nao e informado: o completo, com LIMITE 1000.
DATASET ?=
LIMITE ?= $(if $(DATASET),0,1000)
ESTRUTURA ?= conjunta
EXTRA ?=
SUBCONJUNTOS ?= fase1
DPI ?= 300
DOT_ENTRADA ?=

# ROTULO nomeia os .dot pelo arquivo de dados, para o grafico do n500 nao
# sobrescrever o do n1000.
ROTULO := $(if $(DATASET),$(basename $(notdir $(DATASET))),completo)
OPCAO_DATASET := $(if $(DATASET),--dataset $(DATASET),)

# Qual conjunto de dados: fase1 (amostra uniforme) ou fase2 (recorte denso).
CONJUNTO := $(if $(findstring subconjuntos/fase2,$(DATASET)),fase2,fase1)

# A planaridade sobre os dados novos vai para fase1_nova, para nao misturar com
# os resultados originais da Fase I.
PASTA_PLANARIDADE := $(if $(filter fase2,$(CONJUNTO)),results/fase1_nova/planaridade,results/fase1/planaridade)
PASTA_INTERFERENCIA := results/$(CONJUNTO)/interferencia
PASTA_CANDIDATO := results/$(CONJUNTO)/candidato
PASTA_AGM := results/$(CONJUNTO)/agm

# Fase II pela linha do Makefile. ALGORITMO escolhe a coloracao: gulosa,
# welsh_powell ou exata. MEDICAO e o CSV em que cada execucao acrescenta uma
# linha; DEMO_N e a escala usada na demonstracao ao vivo.
ALGORITMO ?= gulosa
MEDICAO ?= results/execucoes_fase2.csv
# Os modos agm e coloracao_* nao aceitam a estrutura conjunta: quando ESTRUTURA
# esta no padrao, estes alvos usam a lista; um lista ou matriz explicito vale.
ESTRUTURA_FASE2 = $(if $(filter conjunta,$(ESTRUTURA)),lista,$(ESTRUTURA))
DEMO_N ?= 1000
DEMO_DATASET = $(MODELO_FASE2_N)$(DEMO_N).csv

# Mapas versionados do artigo e da apresentacao. Sao renderizados com
# -Glabel="" porque a legenda pertence ao documento que recebe a figura, nao a
# imagem; o .dot ao lado guarda o rotulo original que o programa escreveu.
PASTA_FIGURAS ?= docs/figuras
FIGURAS_N ?= 500
FIGURAS_DATASET = $(MODELO_FASE2_N)$(FIGURAS_N).csv
DPI_FIGURAS ?= 110
# Limite em polegadas: sem ele o neato desenha em 4.000 px e o PNG passa de 4 MB.
LADO_FIGURAS ?= 13

CRIAR_PASTA = @python -c "import os,sys; os.makedirs(sys.argv[1], exist_ok=True)"

TAMANHOS_FASE2 := 10 20 30 40 100 500 1000 5000
TAMANHOS_GRANDES := 100 500 1000 5000
MODELO_FASE2_N := data/subconjuntos/fase2/opencellid_denso_n

# Onde a contagem de vertices e arestas da issue #70 fica gravada.
TABELA_SUBCONJUNTOS ?= docs/CONTAGEM_SUBCONJUNTOS.md

.PHONY: all run dot png candidato interferencia agm coloracao dot-candidato dot-interferencia dot-agm demo demo-exata demo-estruturas mapas-figuras mapas-figuras-png subconjuntos-fase2 subconjuntos-check tabela-subconjuntos tabela-subconjuntos-tela fase2-tudo fase1-nova ajuda test test-fluxo test-integracao test-subconjuntos test-fluxo-fase2 png-dot test-exportar test-integracao-fase2 test-vazamentos benchmark-lista benchmark-coloracao clean

all: $(APP)

ajuda:
	@echo ---------------------------------------------------------------
	@echo BUILD E TESTES
	@echo "  mingw32-make                    compila o grafo.exe"
	@echo "  mingw32-make test               os 17 binarios de teste (as duas fases)"
	@echo "  mingw32-make test-subconjuntos  hashes e contagens travados"
	@echo "  mingw32-make clean              apaga o build"
	@echo ---------------------------------------------------------------
	@echo TESTES DE FLUXO E INTEGRACAO
	@echo "  Fase I:"
	@echo "  mingw32-make test-fluxo         fluxo parcial e leitura de argumentos"
	@echo "  mingw32-make test-integracao    integracao da Fase I"
	@echo "  Fase II:"
	@echo "  mingw32-make test-fluxo-fase2   fluxo medido, 4 antenas"
	@echo "  mingw32-make test-exportar      exportacao de CSVs da AGM e da coloracao"
	@echo "  mingw32-make test-vazamentos    vazamentos e falhas de alocacao"
	@echo "  mingw32-make test-integracao-fase2  tudo da Fase II + dataset real"
	@echo ---------------------------------------------------------------
	@echo DADOS
	@echo "  mingw32-make subconjuntos-fase2   regera os subconjuntos densos"
	@echo "  mingw32-make subconjuntos-check   confere os dois conjuntos"
	@echo "  mingw32-make tabela-subconjuntos  grava $(TABELA_SUBCONJUNTOS)"
	@echo "  mingw32-make tabela-subconjuntos-tela  mostra a tabela sem gravar"
	@echo ---------------------------------------------------------------
	@echo DEMONSTRACAO AO VIVO
	@echo "  mingw32-make demo               o projeto inteiro em N=$(DEMO_N)"
	@echo "  mingw32-make demo-exata         a exata em 10, 20 e 30 antenas"
	@echo "  mingw32-make demo-estruturas    a mesma coloracao em lista e matriz"
	@echo "  mingw32-make mapas-figuras      os 4 mapas em $(PASTA_FIGURAS)"
	@echo ---------------------------------------------------------------
	@echo ALGORITMOS DA FASE II -- DATASET escolhe o arquivo
	@echo "  mingw32-make agm                arvore geradora minima por Kruskal"
	@echo "  mingw32-make coloracao          coloracao do grafo de interferencia"
	@echo "  mingw32-make dot-agm            mapa .dot da arvore geradora minima"
	@echo "  mingw32-make agm-nN             AGM sobre o subconjunto denso nN"
	@echo "  mingw32-make coloracao-nN       coloracao sobre o subconjunto nN"
	@echo ---------------------------------------------------------------
	@echo ANALISES POR TAMANHO. N em 10 20 30 40 100 500 1000 5000
	@echo "  mingw32-make candidato-nN       grafo de cabeamento do nN"
	@echo "  mingw32-make interferencia-nN   grafo de interferencia do nN"
	@echo "  mingw32-make numeros-nN         so os numeros dos dois, sem .dot"
	@echo "  mingw32-make fase2-nN           os dois grafos com mapa e zoom"
	@echo "  mingw32-make fase1-nova-nN      planaridade da Fase I no nN novo"
	@echo ---------------------------------------------------------------
	@echo AGREGADOS
	@echo "  mingw32-make fase2-tudo         fase2-nN para todos os N"
	@echo "  mingw32-make fase1-nova         fase1-nova-nN para N grandes"
	@echo ---------------------------------------------------------------
	@echo DADOS DA FASE I (sem DATASET usa o completo com LIMITE=1000)
	@echo "  mingw32-make run                planaridade"
	@echo "  mingw32-make candidato          grafo de cabeamento"
	@echo "  mingw32-make interferencia      grafo de interferencia"
	@echo "  mingw32-make dot                mapa .dot da planaridade"
	@echo "  mingw32-make dot-candidato      mapa .dot do cabeamento"
	@echo "  mingw32-make dot-interferencia  mapa .dot da interferencia"
	@echo ---------------------------------------------------------------
	@echo IMAGENS E BENCHMARKS
	@echo "  mingw32-make png                converte os .dot da planaridade"
	@echo "  mingw32-make png-dot DOT_ENTRADA=arquivo.dot   converte um .dot"
	@echo "  mingw32-make benchmark-lista    benchmark da lista"
	@echo "  mingw32-make benchmark-coloracao  benchmark da coloracao"
	@echo ---------------------------------------------------------------
	@echo VARIAVEIS
	@echo "  DATASET=arquivo.csv   LIMITE=N   ESTRUTURA=lista|matriz|conjunta"
	@echo "  EXTRA='--opcao valor'  SUBCONJUNTOS=fase1|fase2  DPI=300"
	@echo "  ALGORITMO=gulosa|welsh_powell|exata   MEDICAO=arquivo.csv"
	@echo "  agm e coloracao usam lista quando ESTRUTURA fica no padrao"
	@echo "  DEMO_N=1000   FIGURAS_N=500   DPI_FIGURAS=110"
	@echo ---------------------------------------------------------------

$(BUILD_DIR):
	@cmd /C "if not exist \"$(BUILD_DIR)\" mkdir \"$(BUILD_DIR)\""

$(APP): $(SRC) include/grafo.h include/dataset.h include/analise_planaridade.h \
		include/execucao.h include/exportar_dot.h include/candidato_fibra.h \
		include/interferencia.h include/agm.h include/coloracao.h \
		include/medicao.h include/algoritmos_fase2.h include/exportar_fase2.h \
		include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS)

run: $(APP)
	$(CRIAR_PASTA) "$(PASTA_PLANARIDADE)"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA) $(EXTRA)

dot: $(APP)
	$(CRIAR_PASTA) "$(PASTA_PLANARIDADE)"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA) \
		--dot $(PASTA_PLANARIDADE)/$(ROTULO).dot \
		--dot-mapa $(PASTA_PLANARIDADE)/$(ROTULO)_zoom.dot $(EXTRA)

candidato: $(APP)
	$(CRIAR_PASTA) "$(PASTA_CANDIDATO)"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA) \
		--modo candidato $(EXTRA)

interferencia: $(APP)
	$(CRIAR_PASTA) "$(PASTA_INTERFERENCIA)"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA) \
		--modo interferencia $(EXTRA)

dot-candidato: $(APP)
	$(CRIAR_PASTA) "$(PASTA_CANDIDATO)"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA) \
		--modo candidato \
		--dot $(PASTA_CANDIDATO)/$(ROTULO).dot \
		--dot-mapa $(PASTA_CANDIDATO)/$(ROTULO)_zoom.dot $(EXTRA)

dot-interferencia: $(APP)
	$(CRIAR_PASTA) "$(PASTA_INTERFERENCIA)"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA) \
		--modo interferencia \
		--dot $(PASTA_INTERFERENCIA)/$(ROTULO).dot \
		--dot-mapa $(PASTA_INTERFERENCIA)/$(ROTULO)_zoom.dot $(EXTRA)

# Arvore geradora minima por Kruskal: fibra minima e cruzamentos antes e depois
# da selecao. Acrescenta uma linha ao CSV de medicoes da Fase II.
agm: $(APP)
	$(CRIAR_PASTA) "$(dir $(MEDICAO))"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA_FASE2) \
		--modo agm --saida $(MEDICAO) $(EXTRA)

# Coloracao de vertices do grafo de interferencia. ALGORITMO=gulosa (padrao),
# welsh_powell ou exata.
coloracao: $(APP)
	$(CRIAR_PASTA) "$(dir $(MEDICAO))"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA_FASE2) \
		--modo coloracao_$(ALGORITMO) --saida $(MEDICAO) $(EXTRA)

dot-agm: $(APP)
	$(CRIAR_PASTA) "$(PASTA_AGM)"
	$(CRIAR_PASTA) "$(dir $(MEDICAO))"
	./$(APP) $(OPCAO_DATASET) --limite $(LIMITE) --estrutura $(ESTRUTURA_FASE2) \
		--modo agm --saida $(MEDICAO) \
		--dot $(PASTA_AGM)/$(ROTULO).dot \
		--dot-mapa $(PASTA_AGM)/$(ROTULO)_zoom.dot $(EXTRA)

agm-n%:
	@$(MAKE) --no-print-directory agm DATASET=$(MODELO_FASE2_N)$*.csv

coloracao-n%:
	@$(MAKE) --no-print-directory coloracao DATASET=$(MODELO_FASE2_N)$*.csv

candidato-n%:
	@$(MAKE) --no-print-directory candidato DATASET=$(MODELO_FASE2_N)$*.csv

interferencia-n%:
	@$(MAKE) --no-print-directory interferencia DATASET=$(MODELO_FASE2_N)$*.csv

numeros-n%:
	@$(MAKE) --no-print-directory candidato DATASET=$(MODELO_FASE2_N)$*.csv
	@$(MAKE) --no-print-directory interferencia DATASET=$(MODELO_FASE2_N)$*.csv

fase2-n%:
	@$(MAKE) --no-print-directory dot-interferencia DATASET=$(MODELO_FASE2_N)$*.csv
	@$(MAKE) --no-print-directory dot-candidato DATASET=$(MODELO_FASE2_N)$*.csv

fase1-nova-n%:
	@$(MAKE) --no-print-directory dot DATASET=$(MODELO_FASE2_N)$*.csv

fase2-tudo: $(addprefix fase2-n,$(TAMANHOS_FASE2))

fase1-nova: $(addprefix fase1-nova-n,$(TAMANHOS_GRANDES))

# Demonstracao ao vivo: roda o projeto inteiro sobre o mesmo subconjunto, na
# ordem em que a apresentacao conta a historia. DEMO_N escolhe a escala.
demo: $(APP)
	@echo ================================================================
	@echo [1/6] Fase I: planaridade e cruzamentos sobre N=$(DEMO_N)
	@echo ================================================================
	@$(MAKE) --no-print-directory run DATASET=$(DEMO_DATASET) ESTRUTURA=lista
	@echo ================================================================
	@echo [2/6] Grafo candidato de cabeamento: as rotas possiveis
	@echo ================================================================
	@$(MAKE) --no-print-directory candidato DATASET=$(DEMO_DATASET) ESTRUTURA=lista
	@echo ================================================================
	@echo [3/6] AGM por Kruskal: fibra minima e cruzamentos
	@echo ================================================================
	@$(MAKE) --no-print-directory agm DATASET=$(DEMO_DATASET) ESTRUTURA=lista
	@echo ================================================================
	@echo [4/6] Grafo de interferencia: os conflitos de canal
	@echo ================================================================
	@$(MAKE) --no-print-directory interferencia DATASET=$(DEMO_DATASET) ESTRUTURA=lista
	@echo ================================================================
	@echo [5/6] Coloracao gulosa: quantos canais a heuristica usa
	@echo ================================================================
	@$(MAKE) --no-print-directory coloracao DATASET=$(DEMO_DATASET) ESTRUTURA=lista ALGORITMO=gulosa
	@echo ================================================================
	@echo [6/6] Coloracao Welsh-Powell: a mesma heuristica, outra ordem
	@echo ================================================================
	@$(MAKE) --no-print-directory coloracao DATASET=$(DEMO_DATASET) ESTRUTURA=lista ALGORITMO=welsh_powell

# O NP-dificil na pratica: a exata conclui em 10, demora em 20 e desiste em 30.
# A segunda etapa leva cerca de 13 segundos e a terceira, 60.
demo-exata: $(APP)
	@echo ================================================================
	@echo [1/3] Busca exata com 10 antenas: responde na hora
	@echo ================================================================
	@$(MAKE) --no-print-directory coloracao DATASET=$(MODELO_FASE2_N)10.csv ESTRUTURA=lista ALGORITMO=exata
	@echo ================================================================
	@echo [2/3] Com 20 antenas: cerca de 13 segundos. Aguarde.
	@echo ================================================================
	@$(MAKE) --no-print-directory coloracao DATASET=$(MODELO_FASE2_N)20.csv ESTRUTURA=lista ALGORITMO=exata
	@echo ================================================================
	@echo [3/3] Com 30 antenas: nao termina. Para no limite de 60 segundos.
	@echo ================================================================
	@$(MAKE) --no-print-directory coloracao DATASET=$(MODELO_FASE2_N)30.csv ESTRUTURA=lista ALGORITMO=exata

# Lista contra matriz de adjacencia no mesmo grafo e no mesmo algoritmo.
demo-estruturas: $(APP)
	@echo ================================================================
	@echo [1/2] Coloracao gulosa em LISTA de adjacencia, N=$(DEMO_N)
	@echo ================================================================
	@$(MAKE) --no-print-directory coloracao DATASET=$(DEMO_DATASET) ESTRUTURA=lista ALGORITMO=gulosa
	@echo ================================================================
	@echo [2/2] A mesma coloracao em MATRIZ de adjacencia
	@echo ================================================================
	@$(MAKE) --no-print-directory coloracao DATASET=$(DEMO_DATASET) ESTRUTURA=matriz ALGORITMO=gulosa

# Os quatro mapas do artigo e da apresentacao, sobre o mesmo subconjunto.
mapas-figuras: $(APP)
	$(CRIAR_PASTA) "$(PASTA_FIGURAS)"
	$(CRIAR_PASTA) "$(dir $(MEDICAO))"
	./$(APP) --dataset $(FIGURAS_DATASET) --limite 0 --estrutura lista \
		--dot $(PASTA_FIGURAS)/mapa_1_fase1_planta.dot
	./$(APP) --dataset $(FIGURAS_DATASET) --limite 0 --estrutura lista --modo candidato \
		--dot $(PASTA_FIGURAS)/mapa_2_candidato.dot
	./$(APP) --dataset $(FIGURAS_DATASET) --limite 0 --estrutura lista --modo agm \
		--saida $(MEDICAO) --dot $(PASTA_FIGURAS)/mapa_3_agm.dot
	./$(APP) --dataset $(FIGURAS_DATASET) --limite 0 --estrutura lista --modo interferencia \
		--dot $(PASTA_FIGURAS)/mapa_4_interferencia.dot
	@$(MAKE) --no-print-directory mapas-figuras-png

mapas-figuras-png:
	neato -Tpng -Gdpi=$(DPI_FIGURAS) -Gsize=$(LADO_FIGURAS),$(LADO_FIGURAS) -Glabel="" $(PASTA_FIGURAS)/mapa_1_fase1_planta.dot -o $(PASTA_FIGURAS)/mapa_1_fase1_planta.png
	neato -Tpng -Gdpi=$(DPI_FIGURAS) -Gsize=$(LADO_FIGURAS),$(LADO_FIGURAS) -Glabel="" $(PASTA_FIGURAS)/mapa_2_candidato.dot -o $(PASTA_FIGURAS)/mapa_2_candidato.png
	neato -Tpng -Gdpi=$(DPI_FIGURAS) -Gsize=$(LADO_FIGURAS),$(LADO_FIGURAS) -Glabel="" $(PASTA_FIGURAS)/mapa_3_agm.dot -o $(PASTA_FIGURAS)/mapa_3_agm.png
	neato -Tpng -Gdpi=$(DPI_FIGURAS) -Gsize=$(LADO_FIGURAS),$(LADO_FIGURAS) -Glabel="" $(PASTA_FIGURAS)/mapa_4_interferencia.dot -o $(PASTA_FIGURAS)/mapa_4_interferencia.png

subconjuntos-fase2:
	python scripts/gerar_subconjuntos_fase2.py

subconjuntos-check:
	python scripts/gerar_subconjuntos.py --check
	python scripts/gerar_subconjuntos_fase2.py --check

tabela-subconjuntos: $(APP)
	python scripts/tabela_subconjuntos.py --saida $(TABELA_SUBCONJUNTOS)

tabela-subconjuntos-tela: $(APP)
	python scripts/tabela_subconjuntos.py

# --dot-mapa nao grava um unico _zoom.dot: grava a serie _zoom_1_regiao.dot,
# _zoom_2_noroeste.dot e assim por diante. O alvo pedia o nome que nao existe e
# parava com "can't open" depois de converter so o primeiro mapa, deixando os
# recortes com zoom sem imagem. A lista agora sai de um wildcard.
ZOOM_DOTS = $(wildcard $(PASTA_PLANARIDADE)/$(ROTULO)_zoom_*.dot)

png: $(PASTA_PLANARIDADE)/$(ROTULO).png $(ZOOM_DOTS:.dot=.png)

$(PASTA_PLANARIDADE)/%.png: $(PASTA_PLANARIDADE)/%.dot
	neato -Tpng -Gdpi=$(DPI) $< -o $@

png-dot:
	neato -Tpng -Gdpi=$(DPI) $(DOT_ENTRADA) -o $(basename $(DOT_ENTRADA)).png

test-fluxo: $(APP)
	powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_fluxo_parcial.ps1

test-fluxo-fase2: $(APP)
	powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_fluxo_fase2.ps1

test-exportar: $(APP)
	powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_fluxo_exportacao.ps1

test-integracao-fase2: test test-fluxo-fase2 test-exportar
	powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_integracao_fase2.ps1

# test ja executa test-vazamentos; repeti-lo aqui faria o teste mais lento do
# projeto rodar duas vezes, porque a chamada dentro do test e um make separado.
test-integracao: test test-fluxo test-fluxo-fase2 test-exportar
	powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_integracao_fase1.ps1 -ExigirCompleto

test-subconjuntos: $(APP)
	powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_subconjuntos_estresse.ps1

benchmark-lista: $(APP)
	powershell -NoProfile -ExecutionPolicy Bypass -File scripts/benchmark_lista.ps1 -Subconjuntos $(SUBCONJUNTOS)

benchmark-coloracao: $(BENCH_COLORACAO_APP)
	powershell -NoProfile -ExecutionPolicy Bypass -File scripts/benchmark_coloracao.ps1

$(BENCH_COLORACAO_APP): $(BENCH_COLORACAO_SRC) include/coloracao.h include/interferencia.h \
		include/medicao.h include/dataset.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(BENCH_COLORACAO_SRC) -o $@ $(LDFLAGS)

$(TEST_APP): $(TEST_SRC) include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SRC) -o $@ $(LDFLAGS)

$(OPERACOES_TEST_APP): $(OPERACOES_TEST_SRC) include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(OPERACOES_TEST_SRC) -o $@ $(LDFLAGS)

$(CONEXOES_TEST_APP): $(CONEXOES_TEST_SRC) include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CONEXOES_TEST_SRC) -o $@ $(LDFLAGS)

$(DATASET_TEST_APP): $(DATASET_TEST_SRC) include/dataset.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(DATASET_TEST_SRC) -o $@ $(LDFLAGS)

$(ANALISE_TEST_APP): $(ANALISE_TEST_SRC) include/analise_planaridade.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(ANALISE_TEST_SRC) -o $@ $(LDFLAGS)

$(DOT_TEST_APP): $(DOT_TEST_SRC) include/exportar_dot.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(DOT_TEST_SRC) -o $@ $(LDFLAGS)

$(DISTANCIA_TEST_APP): $(DISTANCIA_TEST_SRC) include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(DISTANCIA_TEST_SRC) -o $@ $(LDFLAGS)

$(PONDERADAS_TEST_APP): $(PONDERADAS_TEST_SRC) include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PONDERADAS_TEST_SRC) -o $@ $(LDFLAGS)

$(CANDIDATO_TEST_APP): $(CANDIDATO_TEST_SRC) include/candidato_fibra.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CANDIDATO_TEST_SRC) -o $@ $(LDFLAGS)

$(INTERFERENCIA_TEST_APP): $(INTERFERENCIA_TEST_SRC) include/interferencia.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INTERFERENCIA_TEST_SRC) -o $@ $(LDFLAGS)

$(COLORACAO_TEST_APP): $(COLORACAO_TEST_SRC) include/coloracao.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(COLORACAO_TEST_SRC) -o $@ $(LDFLAGS)

$(PROPRIEDADES_TEST_APP): $(PROPRIEDADES_TEST_SRC) include/coloracao.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PROPRIEDADES_TEST_SRC) -o $@ $(LDFLAGS)

$(AGM_TEST_APP): $(AGM_TEST_SRC) include/grafo.h include/agm.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(AGM_TEST_SRC) -o $@ $(LDFLAGS)

$(MEDICAO_TEST_APP): $(MEDICAO_TEST_SRC) include/medicao.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(MEDICAO_TEST_SRC) -o $@ $(LDFLAGS)

$(EXECUCAO_TEST_APP): $(EXECUCAO_TEST_SRC) include/execucao.h include/candidato_fibra.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(EXECUCAO_TEST_SRC) -o $@ $(LDFLAGS)

$(EXPORTAR_FASE2_TEST_APP): $(EXPORTAR_FASE2_TEST_SRC) include/exportar_fase2.h include/grafo.h include/utf8io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(EXPORTAR_FASE2_TEST_SRC) -o $@ $(LDFLAGS)

test: $(TEST_APP) $(OPERACOES_TEST_APP) $(CONEXOES_TEST_APP) $(DATASET_TEST_APP) $(ANALISE_TEST_APP) $(DOT_TEST_APP) $(DISTANCIA_TEST_APP) $(PONDERADAS_TEST_APP) $(CANDIDATO_TEST_APP) $(INTERFERENCIA_TEST_APP) $(COLORACAO_TEST_APP) $(PROPRIEDADES_TEST_APP) $(AGM_TEST_APP) $(MEDICAO_TEST_APP) $(EXECUCAO_TEST_APP) $(EXPORTAR_FASE2_TEST_APP)
	./$(TEST_APP)
	./$(OPERACOES_TEST_APP)
	./$(CONEXOES_TEST_APP)
	./$(DATASET_TEST_APP)
	./$(ANALISE_TEST_APP)
	./$(DOT_TEST_APP)
	./$(DISTANCIA_TEST_APP)
	./$(PONDERADAS_TEST_APP)
	./$(CANDIDATO_TEST_APP)
	./$(INTERFERENCIA_TEST_APP)
	./$(COLORACAO_TEST_APP)
	./$(PROPRIEDADES_TEST_APP)
	./$(AGM_TEST_APP)
	./$(MEDICAO_TEST_APP)
	./$(EXECUCAO_TEST_APP)
	./$(EXPORTAR_FASE2_TEST_APP)
	@$(MAKE) --no-print-directory test-vazamentos

clean:
	@cmd /C "if exist \"$(BUILD_DIR)\" rmdir /S /Q \"$(BUILD_DIR)\""

$(VAZAMENTOS_TEST_APP): $(VAZAMENTOS_TEST_SRC) tests/memoria_contador.h include/grafo.h \
		include/utf8io.h include/agm.h include/coloracao.h include/interferencia.h \
		include/candidato_fibra.h include/medicao.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(VAZAMENTOS_TEST_SRC) -o $@ $(VAZAMENTOS_LDFLAGS) $(LDFLAGS)

test-vazamentos: $(VAZAMENTOS_TEST_APP)
	./$(VAZAMENTOS_TEST_APP)