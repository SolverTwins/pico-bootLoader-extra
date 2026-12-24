# Emuladores extra de la PiZero: apunta sus lineas en los menus de pico-bootLoader
# y descarga los sets que falten. No toca los programas ni el updateAll de Frank.
param([switch] $SoloMenu, [string] $Mame, [switch] $Discos, [string] $Idioma = 'es')
$ErrorActionPreference = 'Stop'
function T([string] $a, [string] $b) { if ($Idioma -eq 'es') { return $a } ; return $b }
$raiz = Split-Path -Parent $PSScriptRoot
$emu = Join-Path $raiz 'emu'
if (-not (Test-Path -LiteralPath (Join-Path $emu 'arcade.txt'))) {
    Write-Host (T 'No encuentro /emu/arcade.txt. Ejecuta esto desde la carpeta extra de la microSD.' 'There is no /emu/arcade.txt. Run this from the extra folder of the microSD.') ; exit 1
}
$arcade = 'picoKonami;konami83;Konami 1983-1986',
          'picoGradius;gradius1;Nemesis/Gradius/TwinBee',
          'picoGradius2;gradius2;Gradius II/Gradius III/Devil World',
          'picoCapcom;capcom8;Capcom 1984-1987',
          'picoKonami2;konami2;Konami 1983-1986 (2)',
          'picoDataEast;dataeast;Data East 1987-1990',
          'picoNamco86;namco86;Namco 1984-1987',
          'picoSegaSys1;segasys1;Sega System 1/2',
          'picoIremM62;iremm62;Irem M62',
          'picoTecmo;tecmo;Tecmo 1986-1988',
          'picoKonami88;konami88;Konami 1987-1991',
          'picoKonami90;konami90;Konami 1989-1992 (Tortugas y mas)',
          'picoKonami87;konami87;Konami 1986-1988',
          'picoIremM72;m72;Irem M72',
          'picoCapcom68;capcom68;Capcom 1987-1990 y Pang',
          'picoSNK;snk;SNK 1985-1990',
          'picoTechnos;technos;Tecmo y Technos',
          'picoTaito;taito;Taito 1986-1990',
          'picoMidway;midway;Williams y Midway',
          'picoTaito82;taito82;Taito 1982-1986 e Irem',
          'picoDataEast2;dataeas2;Data East 1984-1988',
          'picoJaleco;jaleco;Jaleco, UPL y Nichibutsu',
          'picoToki;toki;Toki, Snow Bros y Cabal',
          'picoToaplan1;toaplan1;Toaplan 1985-1991',
          'picoSega16;sega16;Sega System 16 (Shinobi y mas)',
          'picoLaserdisc;laserdisc;Laserdisc (Space Ace, Dragon''s Lair...)'
$ordenador = 'picoZXSpectrum;zxspectrum;ZX Spectrum (60 Hz)',
             'picoZXSpectrum50;zxspectrum50;ZX Spectrum (50 Hz)',
             'picoCPC;cpc;Amstrad CPC 6128',
             'picoMSX;msx;MSX y MSX2'
if ($Idioma -ne 'es') { # los nombres del menu en ingles
    function Set-Ingles($l) { return @($l | ForEach-Object { $_.Replace('Tortugas y mas', 'TMNT 2 and more').Replace(' y mas)', ' and more)').Replace(' e Irem', ' and Irem') -replace ' y ', ' and ' }) }
    $arcade = Set-Ingles $arcade ; $ordenador = Set-Ingles $ordenador
}
$latin1 = [System.Text.Encoding]::GetEncoding(28591) # byte a byte: no cambia lo que hay
foreach ($f in @(@('arcade.txt', $arcade), @('computer.txt', $ordenador), @('emulators.txt', ($arcade + $ordenador)))) {
    $ruta = Join-Path $emu $f[0]
    if (-not (Test-Path -LiteralPath $ruta)) { continue }
    $texto = [System.IO.File]::ReadAllText($ruta, $latin1)
    # la version 1 llamaba asi a la de 60 Hz, que ahora es la principal
    $limpio = [regex]::Replace($texto, '(?m)^picoZXSpectrum60;[^\n]*(\n|$)', '')
    # las dos del Spectrum tenian el mismo dibujo, y la de 60 Hz no lo decia
    $limpio = [regex]::Replace($limpio, '(?m)^picoZXSpectrum50;zxspectrum;', 'picoZXSpectrum50;zxspectrum50;')
    $limpio = [regex]::Replace($limpio, '(?m)^picoZXSpectrum;zxspectrum;ZX Spectrum(\r?)$', 'picoZXSpectrum;zxspectrum;ZX Spectrum (60 Hz)$1')
    # Space Ace y Dragon's Lair van ahora dentro del programa de laserdisc
    $limpio = [regex]::Replace($limpio, '(?m)^pico(SpaceAce|DragonsLairHQ);[^\n]*(\n|$)', '')
    $limpio = $limpio.Replace('picoLaserdisc;laserdisc;Laserdisc (Cliff Hanger y mas)', 'picoLaserdisc;laserdisc;Laserdisc (Space Ace, Dragon''s Lair...)')
    if ($limpio -ne $texto) { $texto = $limpio; [System.IO.File]::WriteAllText($ruta, $texto, $latin1) }
    $hay = @($texto -split "`r?`n" | ForEach-Object { ($_ -split ';')[0].Trim() })
    $faltan = @($f[1] | Where-Object { $hay -notcontains ($_ -split ';')[0] })
    if ($faltan.Count) {
        if ($texto -and -not $texto.EndsWith("`n")) { $texto += "`n" }
        [System.IO.File]::WriteAllText($ruta, $texto + ($faltan -join "`n") + "`n", $latin1)
        Write-Host ($(if ($Idioma -eq 'es') { '{0}: {1} lineas nuevas' } else { '{0}: {1} new lines' }) -f $f[0], $faltan.Count)
    } else { Write-Host ($(if ($Idioma -eq 'es') { '{0}: ya estaba' } else { '{0}: already there' }) -f $f[0]) }
}
# Los juegos de los programas de arcade: se copian de tus carpetas de MAME, no se descargan
$lista = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'arcades.json') -Raw -Encoding UTF8 | ConvertFrom-Json

# Los CRC de lo que hay dentro de un zip, leidos de su indice. Asi no vale cualquier
# zip con el mismo nombre: en Amstrad y otros tambien hay un Rygar.zip
$vistos = @{}
function Get-Crcs([string] $ruta) {
    if ($vistos.ContainsKey($ruta)) { return $vistos[$ruta] }
    $crcs = @{}
    try {
        $fs = New-Object System.IO.FileStream($ruta, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
        try {
            $n = [int][Math]::Min($fs.Length, 262144)
            [void]$fs.Seek(-$n, [System.IO.SeekOrigin]::End)
            $b = New-Object byte[] $n
            $leido = 0
            while ($leido -lt $n) { $k = $fs.Read($b, $leido, $n - $leido) ; if ($k -le 0) { break } ; $leido += $k }
        } finally { $fs.Close() }
        $t = $latin1.GetString($b)
        $marca = 'PK' + [char]1 + [char]2
        $p = $t.IndexOf($marca, [System.StringComparison]::Ordinal)
        while ($p -ge 0 -and $p + 46 -le $n) {
            $crcs[[System.BitConverter]::ToUInt32($b, $p + 16).ToString('x8')] = $true
            $p = $t.IndexOf($marca, $p + 4, [System.StringComparison]::Ordinal)
        }
    } catch { }
    $vistos[$ruta] = $crcs
    return $crcs
}
function Get-Puntos([string] $ruta, $quiero) {
    $hay = Get-Crcs $ruta
    $n = 0
    foreach ($c in $quiero) { if ($hay.ContainsKey($c)) { $n++ } }
    return $n
}
# Lo mas completo que hay en la carpeta de un juego: los programas miran todos los zip de
# la carpeta juntos y reconocen cada ROM por su CRC, se llame como se llame el zip
function Get-Completo([string] $destino, $j) {
    $hay = @{}
    if (Test-Path -LiteralPath $destino) {
        foreach ($f in @(Get-ChildItem -LiteralPath $destino -File -Filter '*.zip')) { foreach ($c in (Get-Crcs $f.FullName).Keys) { $hay[$c] = $true } }
    }
    $mejor = @{ parte = 0.0 ; tiene = 0 ; total = 0 }
    foreach ($z in $j.zips.PSObject.Properties) {
        if ($z.Name -eq 'cchip') { continue }
        $n = 0 ; foreach ($c in $z.Value) { if ($hay.ContainsKey($c)) { $n++ } }
        $p = $n / [double]@($z.Value).Count
        if ($p -gt $mejor.parte) { $mejor = @{ parte = $p ; tiene = $n ; total = @($z.Value).Count } }
    }
    return $mejor
}
function Get-Mejor([string] $ruta, $j) { # cuantas ROM de una de sus versiones trae un zip
    $k = 0
    foreach ($z in $j.zips.PSObject.Properties) { if ($z.Name -ne 'cchip') { $k = [Math]::Max($k, (Get-Puntos $ruta $z.Value)) } }
    return $k
}
function Copy-Juegos([string] $carpeta) {
    Write-Host (T 'Buscando los zip...' 'Looking for the zips...')
    $zips = @{}
    Get-ChildItem -LiteralPath $carpeta -Recurse -File -Filter '*.zip' -ErrorAction SilentlyContinue |
        ForEach-Object { $n = $_.BaseName.ToLower() ; if (-not $zips.ContainsKey($n)) { $zips[$n] = @() } ; $zips[$n] += $_.FullName }
    $sin = @() ; $medias = @() ; $puestos = 0
    foreach ($j in $lista) {
        $destino = Join-Path (Join-Path (Join-Path $raiz 'roms') 'arcade') $j.carpeta
        foreach ($z in $j.zips.PSObject.Properties) {
            $mejor = $null ; $mas = 0
            foreach ($r in @($zips[$z.Name] | Where-Object { $_ })) { $k = Get-Puntos $r $z.Value ; if ($k -gt $mas) { $mas = $k ; $mejor = $r } }
            $hacia = Join-Path $destino ($z.Name + '.zip')
            $habia = Test-Path -LiteralPath $hacia
            $tenia = 0
            if ($habia) { $tenia = Get-Puntos $hacia $z.Value }
            if ($mejor -and $mas -gt $tenia) {
                New-Item -ItemType Directory -Force -Path $destino | Out-Null
                if ($habia) { Write-Host ((T '  {0}: cambio {1}.zip por uno mas completo o el de MAME' '  {0}: a more complete {1}.zip takes the place of the one there') -f $j.juego, $z.Name) }
                Copy-Item -LiteralPath $mejor -Destination $hacia -Force
                $vistos.Remove($hacia)
                $tenia = $mas
            }
        }
        $c = Get-Completo $destino $j
        # en las colecciones de MAME juntas (merged) las variantes van dentro del zip del juego
        # principal: no hay un eswatd.zip, esta dentro de eswat.zip
        foreach ($padre in @($j.padre | Where-Object { $_ })) {
            if ($c.parte -ge 1) { break }
            $hacia = Join-Path $destino ($padre + '.zip')
            $mejor = $null ; $mas = 0 ; $tenia = 0
            foreach ($r in @($zips[$padre] | Where-Object { $_ })) { $k = Get-Mejor $r $j ; if ($k -gt $mas) { $mas = $k ; $mejor = $r } }
            if (Test-Path -LiteralPath $hacia) { $tenia = Get-Mejor $hacia $j }
            if ($mejor -and $mas -gt $tenia) {
                New-Item -ItemType Directory -Force -Path $destino | Out-Null
                Copy-Item -LiteralPath $mejor -Destination $hacia -Force
                $vistos.Remove($hacia)
                Write-Host ((T '  {0}: esta dentro de {1}.zip' '  {0}: it is inside {1}.zip') -f $j.juego, $padre)
                $c = Get-Completo $destino $j
            }
        }
        if ($c.tiene) { $puestos++ } else { $sin += ('{0} ({1}.zip)' -f $j.juego, @(@(@($j.zips.PSObject.Properties)[0].Name) + @($j.padre | Where-Object { $_ }))[-1]) }
        if ($c.tiene -and $c.parte -lt 1) { $medias += ('{0} ({1} de {2})' -f $j.juego, $c.tiene, $c.total) }
    }
    Write-Host ((T '{0} de {1} juegos en la tarjeta.' '{0} of {1} games on the card.') -f $puestos, @($lista).Count)
    if ($sin.Count) { Write-Host ((T 'Faltan: ' 'Missing: ') + ($sin -join ', ')) }
    if ($medias.Count) { Write-Host ((T 'Con alguna ROM sin encontrar: ' 'With some ROM not found: ') + ($medias -join ', ')) }
}
. (Join-Path $PSScriptRoot 'ordenadores.ps1')
. (Join-Path $PSScriptRoot 'laserdisc.ps1')
if ($Mame) {
    foreach ($c in ($Mame -split ';')) { if (Test-Path -LiteralPath $c) { Copy-Ordenadores $c ; Copy-Juegos $c ; if ($Discos) { Convert-Discos $c $true } } else { Write-Host (T "No existe $c" "There is no $c") } }
} elseif (-not $SoloMenu) {
    Write-Host ''
    Write-Host (T 'Arrastra aqui una carpeta donde tengas tus zip de MAME y pulsa Enter.' 'Drag a folder with your own MAME zips here and press Enter.')
    Write-Host (T 'Puedes dar varias, una detras de otra. Tus carpetas no se tocan.' 'You can give several, one after another. Your folders are not changed.')
    while ($true) {
        $c = (Read-Host (T 'Carpeta (Enter solo = acabar)' 'Folder (only Enter = finish)')).Trim().Trim('"')
        if (-not $c) { break }
        if (Test-Path -LiteralPath $c) { Copy-Ordenadores $c ; Copy-Juegos $c ; Convert-Discos $c $false } else { Write-Host (T "No existe $c" "There is no $c") }
    }
}
if (-not $SoloMenu -and (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'updateAll.ps1'))) {
    & (Join-Path $PSScriptRoot 'updateAll.ps1') -Sd $raiz -Config (Join-Path $PSScriptRoot 'juegos.json') -All
}
