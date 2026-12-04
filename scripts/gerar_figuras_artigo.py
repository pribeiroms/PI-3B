#!/usr/bin/env python3
"""Gera as figuras do artigo SBC a partir dos CSVs de benchmark (issue #97).

Entradas, todas versionadas em data/benchmarks/:
  coloracao_heuristicas.csv  gulosa e welsh-powell, lista e matriz
  coloracao_exata.csv        busca exata, lista
  agm_lista.csv              Kruskal em lista de adjacencia
  agm_matriz.csv             Kruskal em matriz de adjacencia

Saidas, em docs/figuras/:
  figura_tempo.png            (a) tempo do Kruskal  (b) tempo da coloracao
  figura_canais_memoria.png   (a) canais usados     (b) memoria das estruturas

Reproducao, a partir da raiz do projeto:
  python scripts/gerar_figuras_artigo.py

As figuras sao desenhadas na largura em que entram no artigo, para que a fonte
do grafico saia proxima dos 10 pt da legenda, e em tons de cinza, como exige o
template da SBC.
"""

import argparse
import csv
import os
import statistics
import sys

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

LARGURA_POL = 4.92   # 12,5 cm: a largura com que as figuras entram no .docx
ALTURA_POL = 1.95

ESCALAS = [10, 20, 30, 40, 100, 500, 1000, 5000]


def ler(caminho):
    if not os.path.exists(caminho):
        sys.exit('Nao encontrado: %s. Rode os benchmarks antes '
                 '(veja docs/BENCHMARK_COLORACAO.md).' % caminho)
    with open(caminho, newline='', encoding='utf-8-sig') as f:
        return list(csv.DictReader(f))


def numero(txt):
    """Aceita tanto 1.234 quanto 1,234: os roteiros gravam em cultura invariante,
    mas uma planilha reaberta no Windows pode trocar o separador."""
    txt = (txt or '').strip()
    if not txt:
        return None
    return float(txt.replace(',', '.'))


def mediana_por(linhas, campo_valor, **filtros):
    vals = []
    for l in linhas:
        if all(l.get(k, '').strip() == v for k, v in filtros.items()):
            v = numero(l.get(campo_valor))
            if v is not None:
                vals.append(v)
    return statistics.median(vals) if vals else None


def primeiro(linhas, campo, **filtros):
    for l in linhas:
        if all(l.get(k, '').strip() == v for k, v in filtros.items()):
            v = l.get(campo, '').strip()
            if v:
                return v
    return None


def serie(linhas, campo, agregador=mediana_por, **filtros):
    """Devolve (xs, ys) descartando as escalas sem dado."""
    xs, ys = [], []
    for n in ESCALAS:
        f = dict(filtros, vertices=str(n))
        v = agregador(linhas, campo, **f)
        if v is not None:
            xs.append(n)
            ys.append(v)
    return xs, ys


def estilo():
    plt.rcParams.update({
        'font.family': 'serif', 'font.size': 7,
        'axes.grid': True, 'grid.color': '0.85', 'grid.linewidth': 0.4,
        'axes.linewidth': 0.7, 'axes.labelsize': 7,
        'xtick.labelsize': 6.2, 'ytick.labelsize': 6.2,
        'xtick.major.size': 2, 'ytick.major.size': 2,
    })


def figura_tempo(cor, exata, agm_l, agm_m, destino):
    fig, (a, b) = plt.subplots(1, 2, figsize=(LARGURA_POL, ALTURA_POL))

    x, y = serie(agm_l, 'tempo_kruskal_ms')
    a.loglog(x, y, 'o-', c='black', ms=2.8, lw=0.9, label='Lista')
    x, y = serie(agm_m, 'tempo_kruskal_ms')
    a.loglog(x, y, 's--', c='0.45', ms=2.8, lw=0.9, label='Matriz')
    a.set_xlabel('Antenas (N)')
    a.set_ylabel('Kruskal (ms)')
    a.set_title('(a) AGM por Kruskal', fontsize=7)
    a.legend(frameon=False, fontsize=6, loc='upper left',
             labelspacing=0.2, handlelength=1.6)

    for alg, rot, est, c, ms in (('coloracao_gulosa', 'Gulosa', 'o-', 'black', 2.8),
                                 ('coloracao_welsh_powell', 'Welsh-Powell', 's--', '0.45', 2.8)):
        x, y = serie(cor, 'tempo_ms', algoritmo=alg, estrutura='lista')
        b.loglog(x, y, est, c=c, ms=ms, lw=0.9, label=rot)

    # A exata: os pontos que concluiram e, vazados, os interrompidos no limite.
    ok_x, ok_y, lim_x, lim_y = [], [], [], []
    for n in ESCALAS:
        f = dict(algoritmo='coloracao_exata', estrutura='lista', vertices=str(n))
        v = mediana_por(exata, 'tempo_ms', **f)
        if v is None:
            continue
        (ok_x if primeiro(exata, 'status', **f) == 'ok' else lim_x).append(n)
        (ok_y if primeiro(exata, 'status', **f) == 'ok' else lim_y).append(v)
    if ok_x:
        b.loglog(ok_x, ok_y, '^-', c='0.15', ms=3.6, lw=0.9, label='Exata')
    if lim_x:
        b.loglog(lim_x, lim_y, '^', mfc='none', mec='0.15', ms=3.6, lw=0,
                 label='Interrompida')
        limite = numero(primeiro(exata, 'limite_segundos',
                                 algoritmo='coloracao_exata')) or 60.0
        b.axhline(limite * 1000.0, c='0.55', ls=':', lw=0.7)
        b.text(5200, limite * 1000.0 / 3.7, '%g s' % limite,
               fontsize=5.8, color='0.35', ha='right')
    b.set_ylim(1e-3, 5e8)
    b.set_xlabel('Antenas (N)')
    b.set_ylabel('Coloração (ms)')
    b.set_title('(b) Coloração de vértices (lista)', fontsize=7)
    b.legend(frameon=False, fontsize=5.8, loc='upper left',
             labelspacing=0.2, handlelength=1.6)

    fig.tight_layout(pad=0.25)
    fig.savefig(destino, dpi=400, facecolor='white',
                bbox_inches='tight', pad_inches=0.02)
    plt.close(fig)


def figura_canais_memoria(cor, exata, agm_l, agm_m, destino):
    fig, (a, b) = plt.subplots(1, 2, figsize=(LARGURA_POL, ALTURA_POL))

    xs, dmais1 = [], []
    for n in ESCALAS:
        g = primeiro(cor, 'grau_maximo', algoritmo='coloracao_gulosa',
                     estrutura='lista', vertices=str(n))
        if g:
            xs.append(n)
            dmais1.append(int(g) + 1)
    a.semilogx(xs, dmais1, ':', c='0.6', lw=0.9, marker='.', ms=3.5,
               label=r'Limite $\Delta+1$')
    for alg, rot, est, c in (('coloracao_gulosa', 'Gulosa', 'o-', 'black'),
                             ('coloracao_welsh_powell', 'Welsh-Powell', 's--', '0.45')):
        x, y = serie(cor, 'numero_cores', algoritmo=alg, estrutura='lista')
        a.semilogx(x, y, est, c=c, ms=2.8, lw=0.9, label=rot)
    x, y = serie(exata, 'numero_cores', algoritmo='coloracao_exata',
                 estrutura='lista', status='ok')
    if x:
        a.semilogx(x, y, '^', c='0.15', ms=4.2, label='Exata (ótimo)')
    a.set_xlabel('Antenas (N)')
    a.set_ylabel('Canais (cores)')
    a.set_title('(a) Canais utilizados', fontsize=7)
    a.legend(frameon=False, fontsize=5.8, loc='upper left',
             labelspacing=0.2, handlelength=1.6)

    for linhas, rot, est, c, mfc in (
            (agm_l, 'Candidato, lista', 'o-', 'black', None),
            (agm_m, 'Candidato, matriz', 's--', 'black', 'none')):
        x, y = serie(linhas, 'memoria_grafo_bytes')
        b.loglog(x, y, est, c=c, ms=2.8, lw=0.9, mfc=mfc or c, label=rot)
    for estrutura, rot, est, mfc in (('lista', 'Interf., lista', '^-', None),
                                     ('matriz', 'Interf., matriz', 'v--', 'none')):
        x, y = serie(cor, 'memoria_grafo_bytes',
                     algoritmo='coloracao_gulosa', estrutura=estrutura)
        b.loglog(x, y, est, c='0.55', ms=3.0, lw=0.9,
                 mfc=mfc or '0.55', label=rot)
    b.set_ylim(5e3, 2e11)
    b.set_xlabel('Antenas (N)')
    b.set_ylabel('Memória (bytes)')
    b.set_title('(b) Memória das estruturas', fontsize=7)
    b.legend(frameon=False, fontsize=5.4, loc='upper left',
             labelspacing=0.2, handlelength=1.6)

    fig.tight_layout(pad=0.25)
    fig.savefig(destino, dpi=400, facecolor='white',
                bbox_inches='tight', pad_inches=0.02)
    plt.close(fig)


def main():
    p = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--benchmarks', default='data/benchmarks')
    p.add_argument('--saida', default='docs/figuras')
    args = p.parse_args()

    cor = ler(os.path.join(args.benchmarks, 'coloracao_heuristicas.csv'))
    exata = ler(os.path.join(args.benchmarks, 'coloracao_exata.csv'))
    agm_l = ler(os.path.join(args.benchmarks, 'agm_lista.csv'))
    agm_m = ler(os.path.join(args.benchmarks, 'agm_matriz.csv'))

    os.makedirs(args.saida, exist_ok=True)
    estilo()
    t = os.path.join(args.saida, 'figura_tempo.png')
    cm = os.path.join(args.saida, 'figura_canais_memoria.png')
    figura_tempo(cor, exata, agm_l, agm_m, t)
    figura_canais_memoria(cor, exata, agm_l, agm_m, cm)
    print('Gravado: %s' % t)
    print('Gravado: %s' % cm)


if __name__ == '__main__':
    main()