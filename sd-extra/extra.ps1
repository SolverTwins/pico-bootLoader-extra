# Emuladores extra de la PiZero: apunta sus lineas en los menus de pico-bootLoader
# y descarga los sets que falten. No toca los programas ni el updateAll de Frank.
param([switch] $SoloMenu, [string] $Mame, [switch] $Discos, [string] $Idioma = 'es')
$ErrorActionPreference = 'Stop'
$raiz = Split-Path -Parent $PSScriptRoot
$emu = Join-Path $raiz 'emu'
if (-not (Test-Path -LiteralPath (Join-Path $emu 'arcade.txt'))) {
    Write-Host 'No encuentro /emu/arcade.txt. Ejecuta esto desde la carpeta extra de la microSD.' ; exit 1
}
# El Buscador va el primero del menu Arcade; los demas, por marcas, con los juegos que trae cada uno
$buscador = 'picoBuscador;buscador;Arcade finder (827 games)'
$arcade = 'picoAtari8;atari8;Atari 1 (6) - Centipede, Missile Command, ...',
          'picoAtari16;atari16;Atari 2 (11) - Gauntlet, Paperboy, ...',
          'picoAtariVector;atarivec;Atari 3 (13) - Star Wars, Asteroids, Battlezone, ...',
          'picoCapcom;capcom8;Capcom 1 (13) - Ghosts''n Goblins, Commando, ...',
          'picoCapcom68;capcom68;Capcom 2 (9) - Street Fighter, Pang, ...',
          'picoClasicos;clasicos;Clasicos (25) - Q*bert, Mr. Do''s Castle, ...',
          'picoDataEast84;dataeas2;Data East 1 (20) - Karnov, Cobra-Command, ...',
          'picoDataEast88;dataeast;Data East 2 (13) - Bad Dudes, Caveman Ninja, ...',
          'picoGaelco;gaelco;Gaelco (8) - World Rally, Big Karnak, ...',
          'picoIrem82;iremm62;Irem 1 (14) - Kung-Fu Master, Moon Patrol, ...',
          'picoIremM72;m72;Irem 2 (13) - R-Type, Ninja Spirit, ...',
          'picoJaleco;jaleco;Jaleco 1 (10) - City Connection, Momoko, ...',
          'picoMegaSys1;megasys1;Jaleco 2 (18) - Astyanax, Rod Land, ...',
          'picoKaneko;kaneko;Kaneko (17) - DJ Boy, Kageki, ...',
          'picoKonami2;konami2;Konami 1 (8) - Jackal, Iron Horse, ...',
          'picoKonami87;konami87;Konami 2 (11) - Combat School, Haunted Castle, ...',
          'picoKonami88;konami88;Konami 3 (16) - Los Simpson, Aliens, ...',
          'picoKonami90;konami90;Konami 4 (10) - Tortugas Ninja, Sunset Riders, ...',
          'picoGradius2;gradius2;Konami 5 (4) - Gradius II, Gradius III, ...',
          'picoLaserdisc;laserdisc;Laserdisc (8) - Space Ace, Dragon''s Lair, ...',
          'picoMidway;midway;Midway (17) - Spy Hunter, Rampage, Defender, ...',
          'picoNamco83;namco83;Namco 1 (8) - Super Pac-Man, Dig Dug II, ...',
          'picoNamco86;namco86;Namco 2 (11) - Rolling Thunder, Pac-Land, ...',
          'picoNichibutsu;nichibutsu;Nichibutsu (20) - Terra Cresta, Galivan, ...',
          'picoNintendo;nintendo;Nintendo (6) - Punch-Out!!, Mario Bros., Popeye, ...',
          'picoSegaSys1;segasys1;Sega 1 (18) - Wonder Boy, Flicky, ...',
          'picoSega16;sega16;Sega 2 (25) - Shinobi, Fantasy Zone, ...',
          'picoSystem18;system18;System 18 (10) - Moonwalker, Shadow Dancer, ...',
          'picoSeibu;seibu;Seibu + TAD (13) - Raiden, Toki, Cabal, ...',
          'picoSeta;seta;Seta (10) - Twin Eagle, Meta Fox, ...',
          'picoSNK;snk;SNK 1 (12) - Ikari Warriors, Psycho Soldier, ...',
          'picoSNK68;alpha68;SNK 2 (14) - P.O.W., Time Soldiers, ...',
          'picoTaito82;taito82;Taito 1 (12) - Elevator Action, Qix, ...',
          'picoTaito8;taito8;Taito 2 (12) - Gladiator, Tokio, ...',
          'picoTaito;taito;Taito 3 (18) - Arkanoid, New Zealand Story, ...',
          'picoTaitoB;taitob;Taito 4 (20) - Rambo III, Superman, ...',
          'picoTaitoF2;taitof2;Taito 5 (22) - Liquid Kids, Growl, ...',
          'picoTechnos;technos;Technos (12) - Renegade, Double Dragon 3, ...',
          'picoTecmo;tecmo;Tecmo (14) - Ninja Gaiden, Rygar, ...',
          'picoToaplan1;toaplan1;Toaplan (12) - Snow Bros., Twin Cobra, ...',
          'picoUPL;upl;UPL (10) - Ninja-Kid II, Atomic Robo-Kid, ...',
          'picoVideoSystem;vsystem;Video System (8) - Aero Fighters, Power Spikes, ...'
$consola = 'picoAtari2600;atari2600;Atari 2600',
           'picoAtari5200;atari5200;Atari 5200',
           'picoAtari7800;atari7800;Atari 7800',
           'picoVectrex;vectrex;Vectrex',
           'picoIntellivision;intv;Intellivision'
$portatil = @('picoNGPPlus;ngp;Neo Geo Pocket/Color',
              'picoWonderSwan;wswan;WonderSwan y Color',
              'picoLynx;lynx;Atari Lynx')
$ordenador = 'picoAtari800;atari800;Atari 800XL y 130XE',
             'picoSpectrum;zxspectrum;ZX Spectrum (60 Hz)',
             'picoSpectrum50;zxspectrum50;ZX Spectrum (50 Hz)',
             'picoCPC;cpc;Amstrad CPC 6128',
             'picoMSX;msx;MSX y MSX2'
# Los de Frank que traen varios juegos: el numero, y Galagino con el mismo dibujo que los demas
$frank = @{ 'picoGalagino' = 'picoGalagino;galagin2;Galagino (59) - Pac-Man, Galaga, Green Beret, Track & Field, ...'
            'picoSalamander' = 'picoSalamander;salamander;Salamander (7) - Nemesis, Gradius, TwinBee, ...'
            'picoCPS1' = 'picoCPS1;cps1;CPS1 (36) - Street Fighter II, Final Fight, ...'
            'picoSystem16' = 'picoSystem16;system16;System 16 (6) - Golden Axe, Altered Beast, ...'
            'picoNamcoS1' = 'picoNamcoS1;namcos1;Namco System 1 (6) - Pac-Mania, Splatterhouse, ...'
            'picoNeoGeo' = 'picoNeoGeo;neogeo;Neo Geo (148) - Metal Slug, KOF, ...' }
# Programas nuestros de versiones anteriores que ya no estan: sus juegos estan en los de ahora
$viejos = 'picoSpaceAce', 'picoDragonsLairHQ', 'picoZXSpectrum60', 'picoZXSpectrum', 'picoZXSpectrum50', 'picoIremM62', 'picoDataEast', 'picoDataEast2', 'picoToki', 'picoSeibu89', 'picoTaitoL',
          'picoTaitoAsuka', 'picoArcade83', 'picoArcade84', 'picoClassic82', 'picoAlpha68', 'picoKonamiExtra', 'picoKonami', 'picoGradius', 'picoToaplan2', 'picoKaneko16'
if ($Idioma -ne 'es') { # los nombres del menu en ingles
    $arcade = @($arcade | ForEach-Object { $_.Replace('Clasicos', 'Classics').Replace('Los Simpson', 'The Simpsons').Replace('Tortugas Ninja', 'Ninja Turtles') })
}
$latin1 = [System.Text.Encoding]::GetEncoding(28591) # byte a byte: no cambia lo que hay
$es = $Idioma -eq 'es'
# @(fichero, lo que va primero, lo que va al final). emulators.txt es la lista de todos
foreach ($f in @(@('arcade.txt', @($buscador), $arcade), @('console.txt', @(), $consola), @('computer.txt', @(), $ordenador), @('handheld.txt', @(), $portatil), @('emulators.txt', @($buscador), ($arcade + $ordenador + $consola + $portatil)))) {
    $ruta = Join-Path $emu $f[0]
    if (-not (Test-Path -LiteralPath $ruta)) { continue }
    $texto = [System.IO.File]::ReadAllText($ruta, $latin1)
    $nuestros = @{}
    foreach ($l in @($f[1]) + @($f[2])) { $nuestros[($l -split ';')[0]] = $true }
    foreach ($p in $viejos) { $nuestros[$p] = $true }
    if ($f[0] -eq 'arcade.txt') { foreach ($l in $consola) { $nuestros[($l -split ';')[0]] = $true } }
    $lineas = New-Object 'System.Collections.Generic.List[string]'
    $antes = $false ; $quitadas = 0
    foreach ($l in ($texto.TrimEnd("`r", "`n") -split "`r?`n")) {
        $p = ($l -split ';')[0].Trim()
        $es_linea = $l.Trim() -and -not $l.TrimStart().StartsWith('#')
        if ($es_linea -and $nuestros.ContainsKey($p)) { $quitadas++ ; continue } # se vuelven a poner, con el nombre de ahora
        if ($es_linea -and -not $antes) { foreach ($b in $f[1]) { $lineas.Add($b) } ; $antes = $true }
        if ($es_linea -and $frank.ContainsKey($p)) { $l = $frank[$p] }
        $lineas.Add($l)
    }
    if (-not $antes) { foreach ($b in $f[1]) { $lineas.Add($b) } }
    foreach ($b in $f[2]) { $lineas.Add($b) }
    $nuevo = ($lineas -join "`n") + "`n"
    if ($nuevo -ne $texto) {
        $copia = $ruta + '.antes'
        if (-not (Test-Path -LiteralPath $copia)) { [System.IO.File]::WriteAllText($copia, $texto, $latin1) }
        [System.IO.File]::WriteAllText($ruta, $nuevo, $latin1)
        Write-Host ($(if ($es) { '{0}: puesto al dia, {1} programas nuestros' } else { '{0}: up to date, {1} programs of ours' }) -f $f[0], (@($f[1]).Count + @($f[2]).Count))
    } else { Write-Host ($(if ($es) { '{0}: ya estaba' } else { '{0}: already there' }) -f $f[0]) }
}
# El Arcade finder guarda que juegos hay en la tarjeta: que los vuelva a mirar la proxima vez.
# pics.bin eran las fotos de la 9.5; las de ahora estan en art.bin
foreach ($n in 'have.txt', 'pics.bin') { $v = Join-Path (Join-Path $raiz 'BUSCADOR') $n ; if (Test-Path -LiteralPath $v) { Remove-Item -LiteralPath $v -Force } }
# Los programas de versiones anteriores que siguen en la tarjeta: con ellos los juegos saldrian dos veces
$antiguos = @('extra_Konami1_GreenBeret.uf2', 'extra_Konami6_Nemesis.uf2', 'extra_Konami2_Jackal_PSRAM.uf2', 'extra_Konami3_CombatSchool_PSRAM.uf2', 'extra_Konami4_Simpsons_PSRAM.uf2', 'extra_Konami5_Tortugas_PSRAM.uf2', 'extra_Konami7_GradiusII-III_PSRAM.uf2', 'extra_Capcom84-87_PSRAM.uf2', 'extra_CapcomPang_PSRAM.uf2', 'extra_DataEast84-88_PSRAM.uf2', 'extra_DataEast_PSRAM.uf2', 'extra_Gradius.uf2', 'extra_GradiusII-III_PSRAM.uf2', 'extra_IremM62_PSRAM.uf2', 'extra_IremM72_PSRAM.uf2', 'extra_JalecoUPL_PSRAM.uf2', 'extra_Konami2_PSRAM.uf2', 'extra_Konami86-88_PSRAM.uf2', 'extra_Konami87-91_PSRAM.uf2', 'extra_Konami89-92_PSRAM.uf2', 'extra_KonamiClasicos.uf2', 'extra_Namco84-87_PSRAM.uf2', 'extra_SNK_PSRAM.uf2', 'extra_SegaSystem1-2_PSRAM.uf2', 'extra_SegaSystem16_PSRAM.uf2', 'extra_Taito82-86_PSRAM.uf2', 'extra_Taito_PSRAM.uf2', 'extra_TecmoTechnos_PSRAM.uf2', 'extra_Toaplan85-91_PSRAM.uf2', 'extra_TokiSnowBros_PSRAM.uf2', 'extra_WilliamsMidway_PSRAM.uf2', 'extra_SpaceAce.uf2', 'extra_DragonsLairHQ.uf2', 'extra_ZXSpectrum_50Hz.uf2', 'extra_ZXSpectrum_60Hz.uf2')
$sobran = @(foreach ($d in @(Get-ChildItem -LiteralPath $emu -Directory | Where-Object { $_.Name -match '^\d+$' })) {
        foreach ($n in $antiguos) { $r = Join-Path $d.FullName $n ; if (Test-Path -LiteralPath $r) { Get-Item -LiteralPath $r } }
        # CPS1_PSRAM-obligatoria.uf2, Genesis_504MHz_PSRAM-opcional.uf2, ...: los de las primeras versiones. Salen antes que los nuevos
        Get-ChildItem -LiteralPath $d.FullName -Filter '*_PSRAM-*.uf2' | Where-Object { $_.Name -match '_PSRAM-(obligatoria|opcional)\.uf2$' } })
if ($sobran.Count) {
    Write-Host ''
    Write-Host ($(if ($es) { 'Programas de versiones anteriores, que ya no hacen falta (sus juegos estan en los nuevos):' } else { 'Programs of earlier versions, no longer needed (their games are in the new ones):' }))
    foreach ($x in $sobran) { Write-Host ('  ' + $x.Name) }
    if ((Read-Host ($(if ($es) { 'Los borro? (S/N)' } else { 'Delete them? (Y/N)' }))).Trim() -match '^[sSyY]') {
        foreach ($x in $sobran) { Remove-Item -LiteralPath $x.FullName -Force }
        Write-Host ($(if ($es) { '  {0} borrados' } else { '  {0} deleted' }) -f $sobran.Count)
    } else { Write-Host ($(if ($es) { '  se quedan' } else { '  kept' })) }
}
$son = @(Get-ChildItem -LiteralPath $emu -Directory | Where-Object { $_.Name -match '^\d+$' } | ForEach-Object { @(Get-ChildItem -LiteralPath $_.FullName -Filter '*.uf2').Count } | Sort-Object -Descending)[0]
if ($son -gt 64) {
    Write-Host ''
    Write-Host ($(if ($es) { 'Hay {0} programas. El pico-bootLoader normal solo mira los 64 primeros: faltarian la NES, la Super Nintendo y otros. Graba el de la carpeta BOOTLOADER, que mira 100.' } else { 'There are {0} programs. The stock pico-bootLoader only looks at the first 64: NES, Super Nintendo and others would be missing. Flash the one in the BOOTLOADER folder, which looks at 100.' }) -f $son)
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
$accesorios = 'cchip', 'atarisy1', 'votrsc01a' # van con otro zip: no son un juego
function Get-Completo([string] $destino, $j) {
    $hay = @{}
    if (Test-Path -LiteralPath $destino) {
        foreach ($f in @(Get-ChildItem -LiteralPath $destino -File -Filter '*.zip')) { foreach ($c in (Get-Crcs $f.FullName).Keys) { $hay[$c] = $true } }
    }
    $mejor = @{ parte = 0.0 ; tiene = 0 ; total = 0 }
    foreach ($z in $j.zips.PSObject.Properties) {
        if ($accesorios -contains $z.Name) { continue }
        $n = 0 ; foreach ($c in $z.Value) { if ($hay.ContainsKey($c)) { $n++ } }
        $p = $n / [double]@($z.Value).Count
        if ($p -gt $mejor.parte) { $mejor = @{ parte = $p ; tiene = $n ; total = @($z.Value).Count } }
    }
    return $mejor
}
function Get-Mejor([string] $ruta, $j) { # cuantas ROM de una de sus versiones trae un zip
    $k = 0
    foreach ($z in $j.zips.PSObject.Properties) { if ($accesorios -notcontains $z.Name) { $k = [Math]::Max($k, (Get-Puntos $ruta $z.Value)) } }
    return $k
}
function Copy-Juegos([string] $carpeta) {
    Write-Host 'Buscando los zip...'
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
                if ($habia) { Write-Host ('  {0}: cambio {1}.zip por uno mas completo o el de MAME' -f $j.juego, $z.Name) }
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
                Write-Host ('  {0}: esta dentro de {1}.zip' -f $j.juego, $padre)
                $c = Get-Completo $destino $j
            }
        }
        if ($c.tiene) { $puestos++ } else { $sin += ('{0} ({1}.zip)' -f $j.juego, @(@(@($j.zips.PSObject.Properties)[0].Name) + @($j.padre | Where-Object { $_ }))[-1]) }
        if ($c.tiene -and $c.parte -lt 1) { $medias += ('{0} ({1} de {2})' -f $j.juego, $c.tiene, $c.total) }
    }
    Write-Host ('{0} de {1} juegos en la tarjeta.' -f $puestos, @($lista).Count)
    if ($sin.Count) { Write-Host ('Faltan: ' + ($sin -join ', ')) }
    if ($medias.Count) { Write-Host ('Con alguna ROM sin encontrar: ' + ($medias -join ', ')) }
}
. (Join-Path $PSScriptRoot 'ordenadores.ps1')
. (Join-Path $PSScriptRoot 'laserdisc.ps1')
if ($Mame) {
    foreach ($c in ($Mame -split ';')) { if (Test-Path -LiteralPath $c) { Copy-Ordenadores $c ; Copy-Juegos $c ; if ($Discos) { Convert-Discos $c $true } } else { Write-Host "No existe $c" } }
} elseif (-not $SoloMenu) {
    Write-Host ''
    Write-Host 'Arrastra aqui una carpeta donde tengas zip de MAME, o la de BOBwin, y pulsa Enter.'
    Write-Host 'Puedes dar varias, una detras de otra (por ejemplo BOBwin y despues X:\MAME\ROMS).'
    while ($true) {
        $c = (Read-Host 'Carpeta (Enter solo = seguir)').Trim().Trim('"')
        if (-not $c) { break }
        if (Test-Path -LiteralPath $c) { Copy-Ordenadores $c ; Copy-Juegos $c ; Convert-Discos $c $false } else { Write-Host "No existe $c" }
    }
}
if (-not $SoloMenu -and (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'updateAll.ps1'))) {
    & (Join-Path $PSScriptRoot 'updateAll.ps1') -Sd $raiz -Config (Join-Path $PSScriptRoot 'juegos.json') -All
}
