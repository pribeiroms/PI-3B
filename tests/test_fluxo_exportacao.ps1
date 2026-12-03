# Teste de integracao da exportacao CSV da Fase II (issue #89).
# Roda o grafo.exe nos modos agm e coloracao_*, em lista e matriz, e confere os
# CSVs gerados por --exportar contra o que o proprio programa imprime.
$ErrorActionPreference = 'Continue'
Set-Location (Split-Path -Parent $PSScriptRoot)

$exe = './build/grafo.exe'
$n100 = 'data/subconjuntos/fase2/opencellid_denso_n100.csv'
$n10 = 'data/subconjuntos/fase2/opencellid_denso_n10.csv'
$pasta = 'build/teste_exportar_fluxo'
$invariante = [System.Globalization.CultureInfo]::InvariantCulture

function Falhar([string]$mensagem) {
    Write-Host "FALHOU: $mensagem"
    exit 1
}

function Conferir([bool]$condicao, [string]$mensagem) {
    if (-not $condicao) { Falhar $mensagem }
}

function Executar([string[]]$argumentos) {
    $texto = & $exe @argumentos 2>&1 | Out-String
    return [pscustomobject]@{ Codigo = $LASTEXITCODE; Texto = $texto }
}

function Numero([string]$texto, [string]$padrao) {
    $m = [regex]::Match($texto, $padrao)
    Conferir $m.Success "padrao nao encontrado na saida: $padrao"
    return [double]::Parse($m.Groups[1].Value, $invariante)
}

Conferir (Test-Path $exe) 'build/grafo.exe nao existe; rode mingw32-make antes.'
if (Test-Path $pasta) { Remove-Item -Recurse -Force $pasta }
New-Item -ItemType Directory -Path $pasta | Out-Null

function ExportarAgm([string]$estrutura) {
    $prefixo = "$pasta/agm_$estrutura"
    $r = Executar @('--dataset', $n100, '--limite', '0', '--modo', 'agm',
        '--estrutura', $estrutura, '--saida', "$pasta/medicoes.csv",
        '--exportar', $prefixo)
    Conferir ($r.Codigo -eq 0) "agm $estrutura terminou com codigo $($r.Codigo)"
    Conferir (Test-Path "${prefixo}_vertices.csv") "agm ${estrutura}: sem CSV de vertices"
    Conferir (Test-Path "${prefixo}_arestas.csv") "agm ${estrutura}: sem CSV de arestas"
    $vertices = @(Import-Csv "${prefixo}_vertices.csv")
    $arestas = @(Import-Csv "${prefixo}_arestas.csv")
    $totalVertices = Numero $r.Texto 'Vertices: (\d+)'
    $totalArestas = Numero $r.Texto 'Arestas selecionadas: (\d+)'
    $custo = Numero $r.Texto 'Fibra minima: ([0-9.]+) km'
    Conferir ($vertices.Count -eq $totalVertices) "agm ${estrutura}: vertices no CSV diferem do relatorio"
    Conferir ($arestas.Count -eq $totalArestas) "agm ${estrutura}: arestas no CSV diferem do relatorio"
    $soma = 0.0
    foreach ($a in $arestas) { $soma += [double]$a.peso_km }
    Conferir ([math]::Abs($soma - $custo) -lt 0.001) "agm ${estrutura}: soma dos pesos ($soma) difere da fibra minima ($custo)"
    return [pscustomobject]@{ Arestas = $arestas.Count; Soma = $soma }
}

function ExportarColoracao([string]$modo, [string]$dataset, [string]$estrutura) {
    $prefixo = "$pasta/${modo}_$estrutura"
    $r = Executar @('--dataset', $dataset, '--limite', '0', '--modo', $modo,
        '--estrutura', $estrutura, '--saida', "$pasta/medicoes.csv",
        '--exportar', $prefixo)
    Conferir ($r.Codigo -eq 0) "$modo $estrutura terminou com codigo $($r.Codigo)"
    Conferir (Test-Path "${prefixo}_vertices.csv") "$modo ${estrutura}: sem CSV de vertices"
    Conferir (-not (Test-Path "${prefixo}_arestas.csv")) "$modo ${estrutura}: a coloracao nao deve gerar CSV de arestas"
    $vertices = @(Import-Csv "${prefixo}_vertices.csv")
    $totalVertices = Numero $r.Texto 'Vertices: (\d+)'
    $cores = Numero $r.Texto 'Cores usadas \(canais\): (\d+)'
    Conferir ($vertices.Count -eq $totalVertices) "$modo ${estrutura}: vertices no CSV diferem do relatorio"
    $maximo = 0
    foreach ($v in $vertices) {
        Conferir ([int]$v.canal -eq ([int]$v.cor + 1)) "$modo ${estrutura}: canal diferente de cor + 1 no vertice $($v.indice)"
        if ([int]$v.canal -gt $maximo) { $maximo = [int]$v.canal }
    }
    Conferir ($maximo -eq $cores) "$modo ${estrutura}: canal maximo ($maximo) difere das cores usadas ($cores)"
    return $cores
}

# AGM: lista e matriz devem dar a mesma fibra e o mesmo numero de arestas.
$lista = ExportarAgm 'lista'
$matriz = ExportarAgm 'matriz'
Conferir ($lista.Arestas -eq $matriz.Arestas) 'agm: lista e matriz com numeros de arestas diferentes'
Conferir ([math]::Abs($lista.Soma - $matriz.Soma) -lt 0.001) 'agm: lista e matriz com fibra diferente'

# Coloracao: o numero de cores nao pode depender da estrutura.
foreach ($modo in @('coloracao_gulosa', 'coloracao_welsh_powell')) {
    $a = ExportarColoracao $modo $n100 'lista'
    $b = ExportarColoracao $modo $n100 'matriz'
    Conferir ($a -eq $b) "$modo : cores diferentes entre lista ($a) e matriz ($b)"
}
$a = ExportarColoracao 'coloracao_exata' $n10 'lista'
$b = ExportarColoracao 'coloracao_exata' $n10 'matriz'
Conferir ($a -eq $b) "coloracao_exata : cores diferentes entre lista ($a) e matriz ($b)"

# Argumentos invalidos: codigo 2, sem arquivos.
$r = Executar @('--modo', 'fase1', '--exportar', "$pasta/x")
Conferir ($r.Codigo -eq 2) "--exportar com --modo fase1 deveria dar codigo 2 (deu $($r.Codigo))"
$r = Executar @('--modo', 'candidato', '--exportar', "$pasta/x")
Conferir ($r.Codigo -eq 2) "--exportar com --modo candidato deveria dar codigo 2 (deu $($r.Codigo))"
$r = Executar @('--dataset', $n100, '--modo', 'agm', '--exportar')
Conferir ($r.Codigo -eq 2) "--exportar sem valor deveria dar codigo 2 (deu $($r.Codigo))"
$r = Executar @('--modo', 'agm', '--exportar', "$pasta/x", '--exportar', "$pasta/y")
Conferir ($r.Codigo -eq 2) "--exportar repetido deveria dar codigo 2 (deu $($r.Codigo))"
Conferir (-not (Test-Path "$pasta/x_vertices.csv")) 'argumentos invalidos nao devem gerar arquivos'

# Diretorio inexistente: erro de execucao (codigo 1), sem criar o diretorio.
$r = Executar @('--dataset', $n100, '--limite', '0', '--modo', 'agm',
    '--saida', "$pasta/medicoes.csv", '--exportar', 'build/pasta_que_nao_existe/saida')
Conferir ($r.Codigo -eq 1) "--exportar em diretorio inexistente deveria dar codigo 1 (deu $($r.Codigo))"
Conferir (-not (Test-Path 'build/pasta_que_nao_existe')) 'o programa nao deve criar o diretorio do prefixo'

Remove-Item -Recurse -Force $pasta
Write-Host 'Testes do fluxo de exportacao da Fase II (#89) passaram.'
exit 0