# find_rom.ps1 - acha um jogo para os testes, usado por stress_cores.ps1 e
# test_netplay.ps1.
#
# Os dois olhavam so os arquivos soltos em app\roms\<Sistema>. Quem guarda a
# colecao em outro disco tem ali um atalho de pasta (junction): a bateria pulava
# 39 dos 45 casos e o build saia verde.
#
# A escolha e sempre a mesma para a mesma colecao: pasta por pasta, da mais rasa
# para a mais funda, formato na ordem da lista e, dentro dele, ordem alfabetica.

# Para fixar um jogo neste PC (a escolha automatica caiu num romset ruim, por
# exemplo), uma linha por sistema: Arcade-MAME03=D:\pasta\jogo.zip
# Fica em app\cache, que o git ignora: nome de jogo nao entra no repositorio.
function Get-PinnedRom([string]$App, [string]$System) {
    $file = Join-Path $App "cache\bateria_roms.txt"
    if (-not (Test-Path -LiteralPath $file)) { return $null }
    foreach ($line in (Get-Content -LiteralPath $file -Encoding UTF8)) {
        $k, $v = $line -split '=', 2
        if ($v -and $k.Trim() -eq $System) {
            $v = $v.Trim()
            if ([IO.File]::Exists($v)) { return $v }
            Write-Host ("  [AVISO] {0}: o jogo fixado em bateria_roms.txt nao existe: {1}" -f $System, $v) -ForegroundColor DarkYellow
        }
    }
    return $null
}

function Find-Rom([string]$Dir, [string[]]$Exts, [int]$MaxDirs = 80) {
    if (-not [IO.Directory]::Exists($Dir)) { return $null }
    $queue = New-Object System.Collections.Queue
    $queue.Enqueue($Dir)
    for ($n = 0; $queue.Count -and $n -lt $MaxDirs; $n++) {
        $d = $queue.Dequeue()
        # Disco desligado ou pasta sem permissao: segue com as outras.
        try {
            $files = @([IO.Directory]::GetFiles($d) | Sort-Object)
            $subs  = @([IO.Directory]::GetDirectories($d) | Sort-Object)
        } catch { continue }
        foreach ($e in $Exts) {
            foreach ($f in $files) {
                if ([IO.Path]::GetExtension($f) -eq $e) { return $f }
            }
        }
        foreach ($s in $subs) { $queue.Enqueue($s) }
    }
    return $null
}
