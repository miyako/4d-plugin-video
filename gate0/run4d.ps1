<#
usage: run4d.ps1 METHOD [-Timeout 40] [-Project PATH] [-Headless] [-Compiled]
Prints 4D's output; returns as soon as a PASS line appears, 4D exits or its log stays silent for STALL seconds. Stops only the process
it started. FOURD names another program, for example tool4d.exe.
#>
param([Parameter(Mandatory)][string]$Method, [int]$Timeout = 40, [string]$Project = "$PSScriptRoot\..\Video\Video-test\Project\Video.4DProject", [switch]$Headless, [switch]$Compiled)
$app = $env:FOURD ? $env:FOURD : 'C:\Program Files\4D\4D 21.2\4D\4D.exe'
$stall = $env:STALL ? [int]$env:STALL : 10
$log = Join-Path ([IO.Path]::GetTempPath()) ("run4d-" + [guid]::NewGuid() + ".txt")
$list = @('--dataless', '--project', ('"' + (Resolve-Path $Project).Path + '"'), '--opening-mode', ($Compiled ? 'compiled' : 'interpreted'))
# 4D's GUI ignores --startup-method: the project's On Startup method runs the --user-param method instead.
$list += $Headless ? @('--headless', '--startup-method', $Method) : @('--user-param', $Method)
$p = Start-Process -FilePath $app -ArgumentList $list -RedirectStandardOutput $log -RedirectStandardError "$log.err" -PassThru
function Read-Log { try { $f = [IO.File]::Open($log, 'Open', 'Read', 'ReadWrite'); $r = [IO.StreamReader]::new($f); $t = $r.ReadToEnd(); $r.Dispose(); $t } catch { '' } }
$end = (Get-Date).AddSeconds($Timeout); $size = -1; $quiet = Get-Date; $text = ''
while (-not $p.HasExited -and (Get-Date) -lt $end) {
    $text = Read-Log
    if ($text -match '(?m)^PASS\s*$') { break }
    if ($text -match 'Intercepted Dialog') { Start-Sleep 1; break }
    if ($text.Length -ne $size) { $size = $text.Length; $quiet = Get-Date }
    if (((Get-Date) - $quiet).TotalSeconds -ge $stall) { break }
    Start-Sleep -Milliseconds 200
}
[void]$p.WaitForExit(5000)
$text = Read-Log
$ok = $text -match '(?m)^PASS\s*$'
if (-not $p.HasExited) { if (-not $ok) { "STOPPED without PASS" } else { "STOPPED after PASS: 4D did not quit" }; Stop-Process -Id $p.Id -Force; [void]$p.WaitForExit(3000) }
elseif ($p.ExitCode -ne 0) { "4D ended with code $($p.ExitCode)" }
$text; Get-Content "$log.err" -ErrorAction SilentlyContinue
Remove-Item $log, "$log.err" -ErrorAction SilentlyContinue
exit ($ok ? 0 : 1)
