# Compara o S@rgento do cartao SD com o original deste PC. So le, nao altera nada.
param([string]$Raiz)
$originais = @{
  'sargento' = "$PSScriptRoot\build\apps\sargento\boot.dol"
}
if (-not $Raiz) {
  $Raiz = Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Name -ne 'C' -and (Test-Path "$($_.Root)apps") } | Select-Object -First 1 -ExpandProperty Root
}
if (-not $Raiz) { 'Nao achei o cartao: nenhum disco, fora o C:, tem a pasta apps.'; exit 1 }
"Cartao: $Raiz"
foreach ($nome in 'sargento') {
  $copia = Join-Path $Raiz "apps\$nome\boot.dol"
  if (-not (Test-Path $copia)) { "$nome : nao esta no cartao"; continue }
  try { $c = [IO.File]::ReadAllBytes($copia) } catch { "$nome : ERRO AO LER do cartao: $($_.Exception.Message)"; continue }
  $o = [IO.File]::ReadAllBytes($originais[$nome])
  $dif = 0; $primeiros = @()
  $n = [Math]::Min($c.Length, $o.Length)
  for ($i = 0; $i -lt $n; $i++) {
    if ($c[$i] -ne $o[$i]) { $dif++; if ($primeiros.Count -lt 8) { $primeiros += ('{0:X6}: {1:X2} virou {2:X2}' -f $i, $o[$i], $c[$i]) } }
  }
  if ($dif -eq 0 -and $c.Length -eq $o.Length) { "$nome : IGUAL ao original ($n bytes)" }
  else { "$nome : DIFERENTE, $dif bytes trocados, tamanho $($c.Length) (original $($o.Length))"; $primeiros | ForEach-Object { "    $_" } }
}
