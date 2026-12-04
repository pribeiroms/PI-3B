param(
    [ValidateSet('lista', 'matriz')]
    [string]$Estrutura = 'lista',
    [int]$Repeticoes = 5,
    [string]$Saida = ''
)

# Coleta os experimentos da AGM (issue #77).
#
# Os numeros nao sao mais extraidos do texto impresso no terminal: o programa
# ja grava uma linha por execucao no CSV de medicoes da Fase II, com o tempo do
# Kruskal medido por cronometro de alta resolucao em vez do tempo do processo
# inteiro. Este roteiro passa --saida apontando para um arquivo temporario,
# apagado antes de cada execucao, e le a unica linha que sobra.
#
# O tempo de processo continua sendo registrado, em coluna propria, porque mede
# outra coisa: inclui abertura do processo, leitura do dataset, construcao do
# grafo candidato e deteccao de cruzamentos. Serve de referencia, nao de medida
# do algoritmo.

$ErrorActionPreference = 'Stop'
if ($Repeticoes -lt 1) { throw 'Repeticoes deve ser maior que zero.' }
$raizProjeto = Split-Path -Parent $PSScriptRoot
$executavel = Join-Path $raizProjeto 'build/grafo.exe'
if ([string]::IsNullOrEmpty($Saida)) { $Saida = "results/agm_$Estrutura.csv" }
$destino = Join-Path $raizProjeto $Saida
$idExecucao = [guid]::NewGuid().ToString('N')
$tamanhos = @(10, 20, 30, 40, 100, 500, 1000, 5000)
$cult = [Globalization.CultureInfo]::InvariantCulture

Push-Location $raizProjeto
try {
    if (-not (Test-Path -LiteralPath $executavel)) { throw 'Execute mingw32-make antes do benchmark.' }
    if (Test-Path -LiteralPath $destino) { throw "O arquivo ja existe; escolha outro -Saida: $destino" }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $destino) | Out-Null
    $registros = [System.Collections.Generic.List[object]]::new()
    $compilador = ((& gcc --version | Select-Object -First 1) -join '').Trim()
    $processador = $env:PROCESSOR_IDENTIFIER
    $medicaoRelativa = "build/agm-$idExecucao.medicao.csv"
    $medicao = Join-Path $raizProjeto $medicaoRelativa
    foreach ($n in $tamanhos) {
        $dataset = "data/subconjuntos/fase2/opencellid_denso_n$n.csv"
        if (-not (Test-Path -LiteralPath $dataset)) { throw "Subconjunto ausente: $dataset" }
        for ($rep = 1; $rep -le $Repeticoes; $rep++) {
            $stdout = Join-Path $raizProjeto "build/agm-$idExecucao-$Estrutura-$n-$rep.stdout.log"
            $stderr = Join-Path $raizProjeto "build/agm-$idExecucao-$Estrutura-$n-$rep.stderr.log"
            if (Test-Path -LiteralPath $medicao) { Remove-Item -LiteralPath $medicao -Force }
            $argumentos = '--modo agm --dataset "{0}" --limite 0 --estrutura {1} --saida "{2}"' -f `
                $dataset, $Estrutura, $medicaoRelativa
            $timer = [Diagnostics.Stopwatch]::StartNew()
            $processo = Start-Process -FilePath $executavel -ArgumentList $argumentos -WorkingDirectory $raizProjeto `
                -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $stdout -RedirectStandardError $stderr
            $timer.Stop()
            if ($processo.ExitCode -ne 0) { throw "AGM falhou N=$n repeticao=$rep : $(Get-Content -Raw $stderr)" }
            if (-not (Test-Path -LiteralPath $medicao)) {
                throw "O programa nao gravou a medicao em N=$n repeticao=$rep. Consulte $stderr"
            }
            $linhas = @(Import-Csv -LiteralPath $medicao)
            if ($linhas.Count -ne 1) {
                throw "Esperava uma linha de medicao em N=$n repeticao=$rep e vieram $($linhas.Count). Consulte $medicao"
            }
            $linha = $linhas[0]
            if ($linha.algoritmo -ne 'kruskal' -or $linha.estrutura -ne $Estrutura -or
                [int]$linha.vertices -ne $n -or $linha.status -ne 'ok') {
                throw ("Medicao inesperada em N=$n repeticao=${rep}: algoritmo=$($linha.algoritmo), " +
                       "estrutura=$($linha.estrutura), vertices=$($linha.vertices), status=$($linha.status).")
            }
            $registros.Add([pscustomobject]@{
                benchmark_id = $idExecucao; estrutura = $Estrutura; dataset = $dataset
                repeticao = $rep
                vertices = [int]$linha.vertices
                arestas = [int]$linha.arestas
                tempo_kruskal_ms = $linha.tempo_ms
                tempo_processo_ms = [string]::Format($cult, '{0:F3}', $timer.Elapsed.TotalMilliseconds)
                memoria_grafo_bytes = [long]$linha.memoria_grafo_bytes
                memoria_auxiliar_bytes = [long]$linha.memoria_auxiliar_bytes
                custo_agm_km = $linha.custo_agm_km
                status = $linha.status
                compilador = $compilador; sistema = [Environment]::OSVersion.ToString()
                processador = $processador
            })
            Write-Output ("$Estrutura N=$n repeticao=${rep}: V=$($linha.vertices), E=$($linha.arestas), " +
                "custo=$($linha.custo_agm_km) km, memoria auxiliar=$($linha.memoria_auxiliar_bytes) bytes, " +
                "kruskal=$($linha.tempo_ms) ms, processo=$($timer.Elapsed.TotalMilliseconds.ToString('F3', $cult)) ms")
        }
    }
    if (Test-Path -LiteralPath $medicao) { Remove-Item -LiteralPath $medicao -Force }
    $registros | Export-Csv -LiteralPath $destino -NoTypeInformation -Encoding UTF8
    Write-Output "Benchmark salvo em $destino ($($registros.Count) execucoes)."
} finally { Pop-Location }