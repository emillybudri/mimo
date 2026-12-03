# Mimo · (c) 2026 Emilly Budri · MIT License · https://github.com/emillybudri/mimo
param(
    [string]$Exe = "$PSScriptRoot\..\dist\mimo.exe",
    [int]$Minutos = 10
)
$ErrorActionPreference = 'Stop'
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class Gui {
    [DllImport("user32.dll")] public static extern uint GetGuiResources(IntPtr process, uint flags);
}
"@
$dados = Join-Path $env:TEMP "mimo-medicao"
Remove-Item -Recurse -Force $dados -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $dados | Out-Null
$ini = @"
[Geral]
Tema=rosa

[relogio]
Tipo=relogio

[calendario]
Tipo=calendario

[tarefas]
Tipo=tarefas

[sistema]
Tipo=sistema
"@
[IO.File]::WriteAllText("$dados\mimo.ini", $ini)

$inicio = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath $Exe -ArgumentList @('--dados', "`"$dados`"") -PassThru
$null = $p.WaitForInputIdle(10000)
$abrir = $inicio.ElapsedMilliseconds
Start-Sleep -Seconds 5
$p.Refresh()
$cpu0 = $p.TotalProcessorTime.TotalMilliseconds
$amostras = @()
for ($i = 0; $i -lt $Minutos * 6; $i++) {
    Start-Sleep -Seconds 10
    $p.Refresh()
    $amostras += $p.WorkingSet64
}
$p.Refresh()
$cpu = $p.TotalProcessorTime.TotalMilliseconds - $cpu0
$resultado = [ordered]@{
    'Tamanho do mimo.exe'             = '{0:N0} KB' -f ((Get-Item $Exe).Length / 1KB)
    'Tempo até abrir'                 = "$abrir ms"
    'Memória em uso (média)'          = '{0:N1} MB' -f (($amostras | Measure-Object -Average).Average / 1MB)
    'Memória privada'                 = '{0:N1} MB' -f ($p.PrivateMemorySize64 / 1MB)
    'CPU por hora (4 widgets)'        = '{0:N1} s' -f ($cpu / $Minutos * 60 / 1000)
    'CPU média'                       = '{0:N3} %' -f ($cpu / ($Minutos * 60 * 1000) / [Environment]::ProcessorCount * 100)
    'Threads'                         = $p.Threads.Count
    'Handles'                         = $p.HandleCount
    'Objetos GDI'                     = [Gui]::GetGuiResources($p.Handle, 0)
}
Stop-Process -Id $p.Id
Remove-Item -Recurse -Force $dados -ErrorAction SilentlyContinue
$resultado.GetEnumerator() | ForEach-Object { '| {0} | {1} |' -f $_.Key, $_.Value }
