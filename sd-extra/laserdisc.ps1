# Juegos de laserdisc: convierte los videos de Daphne (BOBwin\roms\daphne) en la
# pelicula .pld que lee la placa. Us vs. Them y Cobra Command no estan en Daphne: los
# suyos son los discos .chd de MAME. Tus carpetas no se tocan. Lo llama extra.ps1.
$peliculas = @(
    @{ txt = 'cliff.txt' ; juego = 'Cliff Hanger'       ; carpeta = 'CLIFFHGR' ; pld = 'cliff.pld' ; mb = 240 },
    @{ txt = 'sdq.txt'   ; juego = 'Super Don Quix-ote' ; carpeta = 'SUPERDQ'  ; pld = 'sdq.pld'   ; mb = 480 },
    @{ txt = 'lair2.txt' ; juego = "Dragon's Lair 2"    ; carpeta = 'DLAIR2'   ; pld = 'lair2.pld' ; mb = 600 },
    @{ txt = 'mach3.txt' ; juego = 'M.A.C.H. 3'         ; carpeta = 'MACH3'    ; pld = 'mach3.pld' ; mb = 750 },
    @{ chd = 'usvsthem.chd' ; juego = 'Us vs. Them'     ; carpeta = 'USVSTHEM' ; pld = 'usvsthem.pld' ; mb = 1200 },
    @{ chd = 'cobra.chd' ; juego = 'Cobra Command'      ; carpeta = 'COBRAM3'  ; pld = 'cobram3.pld' ; mb = 1200 },
    @{ txt = 'ace.txt'   ; juego = 'Space Ace'          ; carpeta = 'SPACEACE' ; pld = 'ace.pld'   ; mb = 330 },
    @{ txt = 'lair.txt'  ; juego = "Dragon's Lair"      ; carpeta = 'DLAIR'    ; pld = 'lair.pld'  ; mb = 450 }
)
function Convert-Discos([string] $carpeta, [bool] $si) {
    $exe = Join-Path (Join-Path $PSScriptRoot 'laserdisc') 'ld2pico.exe'
    if (-not (Test-Path -LiteralPath $exe)) { return }
    # cada disco de Daphne es una carpeta acabada en .daphne, con su lista .txt dentro
    $sitios = @(Get-Item -LiteralPath $carpeta) + @(Get-ChildItem -LiteralPath $carpeta -Recurse -Directory -Filter '*.daphne' -ErrorAction SilentlyContinue)
    $chds = @(Get-ChildItem -LiteralPath $carpeta -Recurse -File -Filter '*.chd' -ErrorAction SilentlyContinue)
    $hacer = @()
    foreach ($d in $peliculas) {
        $destino = Join-Path (Join-Path (Join-Path $raiz 'roms') 'arcade') $d.carpeta
        if (Test-Path -LiteralPath (Join-Path $destino $d.pld)) { continue }
        if ($d.chd) {
            $c = $chds | Where-Object { $_.Name -eq $d.chd } | Select-Object -First 1
            if ($c) { $hacer += @{ d = $d ; lista = $c.FullName ; destino = $destino } }
            continue
        }
        foreach ($s in $sitios) {
            $lista = Join-Path $s.FullName $d.txt
            if ((Test-Path -LiteralPath $lista) -and @(Get-ChildItem -LiteralPath $s.FullName -Filter '*.m2v' | Select-Object -First 1).Count) {
                $hacer += @{ d = $d ; lista = $lista ; destino = $destino }
                break
            }
        }
    }
    if (-not $hacer.Count) { return }
    $mb = 0 ; foreach ($h in $hacer) { $mb += $h.d.mb }
    Write-Host ''
    Write-Host ('Laserdisc sin convertir: ' + (($hacer | ForEach-Object { $_.d.juego }) -join ', ') + '.')
    Write-Host ('Ocuparan hasta {0} MB en la tarjeta. Tarda de unos minutos a media hora cada uno.' -f $mb)
    if (-not $si) {
        $r = (Read-Host 'Convertirlos ahora? (S/N)').Trim()
        if ($r -notmatch '^[sSyY]') { return }
    }
    foreach ($h in $hacer) {
        $libre = [long]::MaxValue
        try { $libre = (New-Object System.IO.DriveInfo ([System.IO.Path]::GetPathRoot((Resolve-Path -LiteralPath $raiz).ProviderPath))).AvailableFreeSpace } catch { }
        if ($libre -lt ([long]$h.d.mb * 1MB)) { Write-Host ('  {0}: no cabe, hacen falta {1} MB libres' -f $h.d.juego, $h.d.mb) ; continue }
        New-Item -ItemType Directory -Force -Path $h.destino | Out-Null
        Write-Host ('  {0}: convirtiendo, no cierres su ventana...' -f $h.d.juego)
        $p = Start-Process -FilePath $exe -ArgumentList ('"{0}" "{1}" /go' -f $h.lista, $h.destino) -PassThru -Wait
        if ($p.ExitCode -eq 0) { Write-Host '    hecho' } else { Write-Host '    no se ha podido, o lo has cancelado' }
    }
}
