# Verifica o fluxo medido da Fase II (issues #87 e #88): Kruskal e coloracao
# gravando no CSV de medicao. Complementa test_fluxo_parcial.ps1, que cobre a
# Fase I e a leitura de argumentos.
$ErrorActionPreference = 'Stop'
$raizProjeto = Split-Path -Parent $PSScriptRoot
$executavel = Join-Path $raizProjeto 'build/grafo.exe'
$pastaTeste = Join-Path $raizProjeto ('build/fluxo-fase2-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $pastaTeste | Out-Null

function Executar([string[]]$Argumentos, [int]$Esperado = 0) {
    $ErrorActionPreference = 'Continue'
    $texto = & $executavel @Argumentos 2> (Join-Path $pastaTeste 'stderr.txt')
    $codigo = $LASTEXITCODE
    if ($codigo -ne $Esperado) {
        throw "Codigo $codigo, esperado $Esperado. Argumentos: $Argumentos"
    }
    return ($texto -join "`n")
}

Push-Location $raizProjeto
try {
    # Quatro antenas colineares e proximas, da mesma operadora, formam um K4 de
    # interferencia (4 cores) e um grafo candidato completo, cuja AGM usa as 3
    # arestas consecutivas (cerca de 0,3336 km).
    $fase2 = Join-Path $pastaTeste 'fase2.csv'
    $quatro = Join-Path $pastaTeste 'quatro_antenas.csv'
    @(
        'radio,mcc,net,area,cell,lat,lon,range,samples',
        'GSM,724,2,10,1,0,0,1000,1',
        'GSM,724,2,10,2,0,0.001,1000,1',
        'GSM,724,2,10,3,0,0.002,1000,1',
        'GSM,724,2,10,4,0,0.003,1000,1'
    ) | Set-Content -Encoding ascii -LiteralPath $quatro

    $modos = @('coloracao_gulosa', 'coloracao_welsh_powell', 'coloracao_exata', 'agm')
    $nomes = @('coloracao_gulosa', 'coloracao_welsh_powell', 'coloracao_exata', 'kruskal')
    foreach ($modo in $modos) {
        $null = Executar @('--dataset', $quatro, '--limite', '0', '--modo', $modo, '--saida', $fase2)
    }
    $medicoes = @(Import-Csv -LiteralPath $fase2)
    if ($medicoes.Count -ne 4) { throw 'CSV da Fase II nao tem as quatro medicoes.' }
    for ($i = 0; $i -lt 4; $i++) {
        $m = $medicoes[$i]
        if ($m.algoritmo -ne $nomes[$i] -or $m.estrutura -ne 'lista' -or
            $m.limite_n -ne '0' -or $m.vertices -ne '4' -or $m.arestas -ne '6' -or
            $m.status -ne 'ok' -or $m.memoria_grafo_bytes -notmatch '^[1-9]\d*$') {
            throw "Medicao incorreta para $($nomes[$i])."
        }
        $tempo = [double]::Parse($m.tempo_ms, [Globalization.CultureInfo]::InvariantCulture)
        if ($tempo -lt 0) { throw 'Tempo indisponivel durante teste.' }
        if ($i -lt 3) {
            if ($m.numero_cores -ne '4' -or $m.custo_agm_km -ne '') {
                throw "Resultado incorreto na coloracao $($nomes[$i])."
            }
        } else {
            $custo = [double]::Parse($m.custo_agm_km, [Globalization.CultureInfo]::InvariantCulture)
            if ($m.numero_cores -ne '' -or $custo -lt 0.3335 -or $custo -gt 0.3337) {
                throw 'Custo da AGM incorreto.'
            }
        }
    }

    # Estrutura matriz: mesmo resultado funcional, com a estrutura registrada.
    $matriz = Join-Path $pastaTeste 'matriz.csv'
    $null = Executar @('--dataset', $quatro, '--limite', '0', '--modo', 'coloracao_gulosa',
        '--estrutura', 'matriz', '--saida', $matriz)
    $linhaMatriz = @(Import-Csv -LiteralPath $matriz)[0]
    if ($linhaMatriz.estrutura -ne 'matriz' -or $linhaMatriz.numero_cores -ne '4') {
        throw 'Coloracao em matriz divergiu da lista.'
    }

    # Combinacoes recusadas: saem com codigo 2 antes de carregar o dataset.
    $null = Executar @('--modo', 'coloracao_gulosa', '--estrutura', 'conjunta') 2
    $null = Executar @('--modo', 'agm', '--estrutura', 'conjunta') 2
    $null = Executar @('--modo', 'coloracao_exata', '--dot', 'x.dot') 2

    # Arquivo com outro cabecalho: a medicao e recusada e o arquivo, preservado.
    $outro = Join-Path $pastaTeste 'outro_cabecalho.csv'
    'coluna_a,coluna_b' | Set-Content -Encoding ascii -LiteralPath $outro
    $null = Executar @('--dataset', $quatro, '--limite', '0', '--modo', 'coloracao_gulosa',
        '--saida', $outro) 1
    if ((Get-Content -Raw -LiteralPath $outro).Trim() -ne 'coluna_a,coluna_b') {
        throw 'CSV com outro cabecalho foi alterado.'
    }

    # Saida padrao: sem --saida, grava em results/fase2_medicoes.csv.
    New-Item -ItemType Directory -Path (Join-Path $pastaTeste 'results') | Out-Null
    Push-Location $pastaTeste
    try {
        $null = Executar @('--dataset', $quatro, '--limite', '0', '--modo', 'coloracao_gulosa')
        $padrao = @(Import-Csv 'results/fase2_medicoes.csv')
        if ($padrao.Count -ne 1 -or $padrao[0].algoritmo -ne 'coloracao_gulosa') {
            throw 'Saida padrao da Fase II incorreta.'
        }
    } finally { Pop-Location }
    Write-Output 'Testes do fluxo da Fase II (#87 e #88) passaram.'
} finally { Pop-Location }
