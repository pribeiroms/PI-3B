# Teste de integracao da Fase II (issue #91): roda o programa real sobre os
# subconjuntos densos, em lista e matriz, e confere os resultados e a
# consistencia entre as estruturas. Complementa test_fluxo_fase2.ps1 (quatro
# antenas sinteticas) e test_fluxo_exportacao.ps1.
#
#   -Tamanhos:       subconjuntos de AGM e coloracao gulosa/Welsh-Powell.
#   -TamanhosExata:  subconjuntos pequenos. A exata levou 16 a 27 s no n20 e
#                    tem limite de 60 s no programa; evite tamanhos maiores.
#   -CsvFinal:       se informado, copia o CSV consolidado de medicoes.
param(
    [string]$Tamanhos = '100,500,1000,5000',
    [string]$TamanhosExata = '10,20',
    [string]$CsvFinal = ''
)
$ErrorActionPreference = 'Stop'
$raizProjeto = Split-Path -Parent $PSScriptRoot
$executavel = Join-Path $raizProjeto 'build/grafo.exe'
if (-not (Test-Path -LiteralPath $executavel)) {
    throw 'build/grafo.exe nao existe. Rode mingw32-make antes.'
}
$pastaTeste = Join-Path $raizProjeto ('build/integracao-fase2-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $pastaTeste | Out-Null
$medicoes = Join-Path $pastaTeste 'medicoes.csv'
$cultura = [Globalization.CultureInfo]::InvariantCulture
$estruturas = @('lista', 'matriz')
$nomeCsv = @{
    agm = 'kruskal'
    coloracao_gulosa = 'coloracao_gulosa'
    coloracao_welsh_powell = 'coloracao_welsh_powell'
    coloracao_exata = 'coloracao_exata'
}

function ParaInteiros([string]$Texto) {
    return @($Texto.Split(',') | Where-Object { $_.Trim() -ne '' } | ForEach-Object { [int]$_.Trim() })
}
function ParaNumero([string]$Texto) {
    return [double]::Parse($Texto, $cultura)
}

# Executa um modo em um subconjunto e valida a saida. Nao imprime nada: o que
# escreve na saida padrao entraria no valor de retorno.
function Rodar([int]$N, [string]$Estrutura, [string]$Modo) {
    $rotulo = "n${N} ${Estrutura} ${Modo}"
    $dataset = Join-Path $raizProjeto "data/subconjuntos/fase2/opencellid_denso_n${N}.csv"
    $prefixo = Join-Path $pastaTeste "n${N}_${Estrutura}_${Modo}"
    $erros = Join-Path $pastaTeste 'stderr.txt'
    $ErrorActionPreference = 'Continue'
    $texto = & $executavel --dataset $dataset --limite 0 --estrutura $Estrutura `
        --modo $Modo --saida $medicoes --exportar $prefixo 2> $erros
    $codigo = $LASTEXITCODE
    if ($codigo -ne 0) {
        $detalhe = Get-Content -Raw -LiteralPath $erros
        throw "Codigo $codigo em ${rotulo}. $detalhe"
    }
    $saida = $texto -join "`n"
    $linha = @(Import-Csv -LiteralPath $medicoes)[-1]

    if ($linha.algoritmo -ne $nomeCsv[$Modo] -or $linha.estrutura -ne $Estrutura) {
        throw "Linha do CSV nao corresponde a ${rotulo}."
    }
    if ([int]$linha.vertices -ne $N) { throw "Vertices diferentes de $N em ${rotulo}." }
    if ($linha.memoria_grafo_bytes -notmatch '^[1-9]\d*$') { throw "Memoria invalida em ${rotulo}." }
    if ((ParaNumero $linha.tempo_ms) -lt 0) { throw "Tempo invalido em ${rotulo}." }

    $resultado = [pscustomobject]@{
        N = $N; Estrutura = $Estrutura; Modo = $Modo; Linha = $linha
        Ok = $true; Selecionadas = $null
    }
    if ($linha.status -ne 'ok') {
        if ($Modo -ne 'coloracao_exata') { throw "Status '$($linha.status)' em ${rotulo}." }
        Write-Warning "Coloracao exata sem status ok em ${rotulo}: '$($linha.status)'."
        $resultado.Ok = $false
        return $resultado
    }

    if ($Modo -eq 'agm') {
        if ($saida -notmatch 'Arestas selecionadas: (\d+)') { throw "Sem 'Arestas selecionadas' em ${rotulo}." }
        $sel = [int]$Matches[1]
        if ($saida -notmatch 'Arvores geradas: (\d+)') { throw "Sem 'Arvores geradas' em ${rotulo}." }
        $arvores = [int]$Matches[1]
        if ($sel -ne ($N - $arvores)) { throw "AGM com $sel arestas e $arvores arvores em ${rotulo}." }
        $custo = ParaNumero $linha.custo_agm_km
        $arestas = @(Import-Csv -LiteralPath "${prefixo}_arestas.csv")
        if ($arestas.Count -ne $sel) { throw "CSV de arestas com $($arestas.Count) linhas em ${rotulo}." }
        $soma = 0.0
        foreach ($a in $arestas) { $soma += ParaNumero $a.peso_km }
        if ([math]::Abs($soma - $custo) -gt (0.001 + 0.0001 * $sel)) {
            throw "Soma dos pesos exportados ($soma) difere do custo ($custo) em ${rotulo}."
        }
        $resultado.Selecionadas = $sel
    } else {
        if ($saida -notmatch 'Coloracao valida: sim') { throw "Coloracao nao reportada como valida em ${rotulo}." }
        $cores = [int]$linha.numero_cores
        $vertices = @(Import-Csv -LiteralPath "${prefixo}_vertices.csv")
        if ($vertices.Count -ne $N) { throw "CSV de vertices com $($vertices.Count) linhas em ${rotulo}." }
        $maxCor = -1
        foreach ($v in $vertices) {
            $c = [int]$v.cor
            if ($c -lt 0 -or [int]$v.canal -ne ($c + 1)) { throw "Cor/canal incoerente em ${rotulo}." }
            if ($c -gt $maxCor) { $maxCor = $c }
        }
        if (($maxCor + 1) -ne $cores) { throw "Cores exportadas ($($maxCor + 1)) diferem de $cores em ${rotulo}." }
    }
    return $resultado
}

Push-Location $raizProjeto
try {
    $plano = @()
    $vistos = @{}
    foreach ($n in (ParaInteiros $Tamanhos)) {
        foreach ($m in @('agm', 'coloracao_gulosa', 'coloracao_welsh_powell')) {
            if (-not $vistos.ContainsKey("$n|$m")) { $vistos["$n|$m"] = 1; $plano += [pscustomobject]@{ N = $n; Modo = $m } }
        }
    }
    $pequenos = ParaInteiros $TamanhosExata
    foreach ($n in $pequenos) {
        foreach ($m in @('coloracao_gulosa', 'coloracao_exata')) {
            if (-not $vistos.ContainsKey("$n|$m")) { $vistos["$n|$m"] = 1; $plano += [pscustomobject]@{ N = $n; Modo = $m } }
        }
    }

    $resultados = @{}
    foreach ($p in $plano) {
        foreach ($e in $estruturas) {
            $r = Rodar $p.N $e $p.Modo
            $resultados["$($p.N)|$e|$($p.Modo)"] = $r
            Write-Output ('{0,-7}{1,-8}{2,-24}{3,-6}{4} ms' -f "n$($p.N)", $e, $p.Modo, $(if ($r.Ok) { 'ok' } else { 'AVISO' }), $r.Linha.tempo_ms)
        }
    }

    # Consistencia entre lista e matriz.
    foreach ($p in $plano) {
        $a = $resultados["$($p.N)|lista|$($p.Modo)"]
        $b = $resultados["$($p.N)|matriz|$($p.Modo)"]
        if (-not $a.Ok -or -not $b.Ok) { continue }
        $rotulo = "n$($p.N) $($p.Modo)"
        if ($a.Linha.vertices -ne $b.Linha.vertices -or $a.Linha.arestas -ne $b.Linha.arestas) {
            throw "Vertices/arestas divergem entre lista e matriz em ${rotulo}."
        }
        if ($p.Modo -eq 'agm') {
            if ($a.Selecionadas -ne $b.Selecionadas -or
                [math]::Abs((ParaNumero $a.Linha.custo_agm_km) - (ParaNumero $b.Linha.custo_agm_km)) -gt 0.000001) {
                throw "AGM diverge entre lista e matriz em ${rotulo}."
            }
        } elseif ($a.Linha.numero_cores -ne $b.Linha.numero_cores) {
            throw "Numero de cores diverge entre lista e matriz em ${rotulo}: $($a.Linha.numero_cores) x $($b.Linha.numero_cores)."
        }
    }

    # A coloracao exata nunca usa mais cores que a gulosa.
    foreach ($n in $pequenos) {
        foreach ($e in $estruturas) {
            $g = $resultados["$n|$e|coloracao_gulosa"]
            $x = $resultados["$n|$e|coloracao_exata"]
            if ($g.Ok -and $x.Ok -and [int]$x.Linha.numero_cores -gt [int]$g.Linha.numero_cores) {
                throw "Exata com mais cores que a gulosa em n${n} ${e}."
            }
        }
    }

    $resumo = foreach ($r in $resultados.Values) {
        [pscustomobject]@{
            N = $r.N; Estrutura = $r.Estrutura; Modo = $r.Modo
            Vertices = $r.Linha.vertices; Arestas = $r.Linha.arestas
            Tempo_ms = $r.Linha.tempo_ms; Mem_grafo_B = $r.Linha.memoria_grafo_bytes
            Mem_aux_B = $r.Linha.memoria_auxiliar_bytes; Custo_km = $r.Linha.custo_agm_km
            Cores = $r.Linha.numero_cores; Status = $r.Linha.status
        }
    }
    $resumo | Sort-Object N, Modo, Estrutura | Format-Table -AutoSize | Out-String -Width 200 | Write-Output

    if ($CsvFinal -ne '') {
        $pasta = Split-Path -Parent $CsvFinal
        if ($pasta -and -not (Test-Path -LiteralPath $pasta)) { New-Item -ItemType Directory -Path $pasta | Out-Null }
        Copy-Item -LiteralPath $medicoes -Destination $CsvFinal -Force
        Write-Output "CSV consolidado copiado para $CsvFinal"
    }
    Write-Output "Arquivos da execucao em $pastaTeste"
    Write-Output 'Testes de integracao da Fase II (#91) passaram.'
} finally { Pop-Location }