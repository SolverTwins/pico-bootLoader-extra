# Cleans the microSD of pico-bootLoader. It shows what the chosen board does not need, by
# groups and with the space it takes, and asks for each. Nothing goes without a yes. What it
# does not know it leaves alone, and only lists at the end. Beside itself it leaves two
# files: sobra_placa<N>.txt, all that the board does not need, one by one, and limpieza.txt,
# what was deleted.
#   -Placa 8      the board, by its HW_CONFIG (several: "7,8"). Without it, a menu
#   -Mirar        only look
#   -Sd E:\       the card. Without it, the one this script is on
#   -Idioma en    es or en. Without it, Spanish on a Spanish Windows and English elsewhere
param([string] $Sd, [string] $Placa, [switch] $Mirar, [string] $Idioma)
$ErrorActionPreference = 'Stop'
if (-not $Idioma) { $Idioma = (Get-UICulture).TwoLetterISOLanguageName }
$es = $Idioma -eq 'es'
function T([string] $a, [string] $b) { if ($es) { return $a } ; return $b }

# The boards of pico-bootLoader, and the images each shows: PicoDVI .444, HSTX and LCD .555
$placas = [ordered]@{
    '1'  = '444;Pimoroni Pico DV Demo Base'
    '2'  = '555;Adafruit DVI + microSD, PicoNES PCB'
    '5'  = '555;Adafruit Metro RP2350'
    '6'  = '444;Waveshare RP2350-Zero, PicoNES Mini PCB'
    '7'  = '444;Waveshare RP2350-PiZero'
    '8'  = '555;Adafruit Fruit Jam'
    '9'  = '444;Waveshare RP2350-USB-A, PicoNES Micro PCB'
    '13' = '555;Murmulator M2, PicoSNES PCB'
    '14' = '555;Adafruit Feather RP2350 + TLV320DAC3100'
    '15' = '555;Olimex RP2040-PICO-PC + Pico 2'
    '17' = '555;Pico Computer 3'
    '18' = '555;Waveshare RP2350-PiZero + Liu Szuping PCB'
    '19' = '555;Adafruit Fruit Jam + Touch Deck 2.8'
    '20' = '555;PicoPocket, PicoPocket Royale'
}
if (-not $Sd) { $Sd = Split-Path -Parent $PSScriptRoot }
function Get-Programas([string] $n) { return @(Get-ChildItem -LiteralPath (Join-Path (Join-Path $Sd 'emu') $n) -Recurse -File -Filter '*.uf2' -ErrorAction SilentlyContinue) }
while ($true) {
    if ($Sd.Length -eq 1) { $Sd += ':' }
    if ($Sd -match '^[A-Za-z]:$') { $Sd += '\' }
    if (Test-Path -LiteralPath (Join-Path $Sd 'emu')) { break }
    Write-Host (T "En $Sd no veo la carpeta emu, la de los emuladores." "There is no emu folder, the one of the emulators, in $Sd")
    $x = (Read-Host (T 'Letra de la microSD, por ejemplo E (Enter solo = salir)' 'Letter of the microSD, for example E (only Enter = leave)')).Trim().Trim('"')
    if (-not $x) { exit 1 }
    $Sd = $x
}
$Sd = (Get-Item -LiteralPath $Sd -Force).FullName

# Which board. One without programs on the card is not taken: a wrong number would offer to
# delete the programs of the right one
$hay = @{} ; foreach ($n in $placas.Keys) { $k = @(Get-Programas $n).Count ; if ($k) { $hay[$n] = $k } }
if (-not $hay.Count) { Write-Host (T 'En esta tarjeta no hay programas de ninguna placa, asi que no puedo saber que sobra.' 'There are no programs for any board on this card, so there is no telling what is not needed.') ; exit 1 }
$pedida = $Placa
while ($true) {
    if (-not $pedida) {
        Write-Host '' ; Write-Host (T 'Que placa tienes?' 'Which board do you have?') ; Write-Host ''
        foreach ($n in $placas.Keys) {
            $marca = if ($hay[$n]) { T ('programas en la tarjeta: {0}' -f $hay[$n]) ('programs on the card: {0}' -f $hay[$n]) } else { '-' }
            Write-Host ('  {0,2}  {1,-44} {2}' -f $n, ($placas[$n] -split ';')[1], $marca)
        }
        Write-Host ''
        Write-Host (T 'El numero sale tambien en la pantalla de informacion del menu (HW_CONFIG).' 'The number is also on the information screen of the menu (HW_CONFIG).')
        Write-Host (T 'Si usas la misma tarjeta en varias placas, ponlas todas: 7,8' 'If you use the same card in several boards, give them all: 7,8')
        $pedida = (Read-Host (T 'Numero (Enter solo = salir)' 'Number (only Enter = leave)')).Trim()
        if (-not $pedida) { exit 1 }
    }
    $mias = @($pedida -split '[\s,;]+' | Where-Object { $_ } | Select-Object -Unique)
    $mal = @($mias | Where-Object { -not $placas.Contains($_) }) ; $sin = @($mias | Where-Object { $placas.Contains($_) -and -not $hay[$_] })
    if ($mias.Count -and -not $mal.Count -and -not $sin.Count) { break }
    foreach ($n in $mal) { Write-Host (T "No conozco la placa $n." "I do not know board $n.") }
    foreach ($n in $sin) { Write-Host (T "En la tarjeta no hay programas para la placa $n (emu\$n). Mira si es otra." "There are no programs for board $n (emu\$n) on the card. Is it another one?") }
    if ($Placa) { exit 1 }
    $pedida = ''
}
$cual = $mias -join '_'
$nombre = ($mias | ForEach-Object { '{0} ({1})' -f $_, ($placas[$_] -split ';')[1] }) -join ' + '
$emus = ($mias | ForEach-Object { "emu\$_" }) -join ', '
$formatos = @($mias | ForEach-Object { ($placas[$_] -split ';')[0] } | Select-Object -Unique)
Write-Host '' ; Write-Host ((T 'Placa {0}' 'Board {0}') -f $nombre)
$diario = Join-Path $PSScriptRoot 'limpieza.txt'
$informe = Join-Path $PSScriptRoot "sobra_placa$cual.txt"
$script:ganado = [long]0
$script:sobra = [long]0
$script:quitados = New-Object 'System.Collections.Generic.HashSet[string]'
$script:apuntes = New-Object 'System.Collections.Generic.List[string]'
# on the card a file takes whole clusters: it shows with thousands of small images
$script:trozo = [long]0
try { $script:trozo = [long]@(Get-CimInstance Win32_Volume -Filter ("DriveLetter='{0}:'" -f $Sd.Substring(0, 1)))[0].BlockSize } catch { }
function Get-Gasto([long] $n) { if ($script:trozo -gt 0) { return [long]([Math]::Ceiling($n / [double]$script:trozo) * $script:trozo) } ; return $n }

function Get-Tam([long] $n) {
    if ($n -ge 1GB) { return ('{0:N1} GB' -f ($n / 1GB)) }
    if ($n -ge 1MB) { return ('{0:N0} MB' -f ($n / 1MB)) }
    return ('{0:N0} KB' -f [Math]::Ceiling($n / 1KB))
}
function Join-Sitio { $p = $Sd ; foreach ($x in $args) { $p = Join-Path $p $x } ; return $p }
function Get-Corto([string] $ruta) { return $ruta.Substring($Sd.TrimEnd('\', '/').Length).TrimStart('\', '/') }
function Get-Peso($e) {
    if (-not $e.PSIsContainer) { return (Get-Gasto $e.Length) }
    $n = [long]0
    foreach ($f in @(Get-ChildItem -LiteralPath $e.FullName -Recurse -Force -File -ErrorAction SilentlyContinue)) { $n += (Get-Gasto $f.Length) }
    return $n
}
function Remove-Cosa($e) {
    $n = Get-Peso $e
    $corto = Get-Corto $e.FullName
    try {
        Remove-Item -LiteralPath $e.FullName -Recurse -Force
        $script:ganado += $n
        [void]$script:quitados.Add($e.FullName)
        Add-Content -LiteralPath $diario -Value ('{0:yyyy-MM-dd HH:mm}  {1}  ({2})' -f (Get-Date), $corto, (Get-Tam $n)) -Encoding UTF8
        return $true
    } catch { Write-Host ((T '   no he podido con {0}: {1}' '   {0} would not go: {1}') -f $corto, $_.Exception.Message) ; return $false }
}
function Test-Si([string] $pregunta) {
    if ($Mirar) { return $false }
    return ((Read-Host ($pregunta + (T ' (S/N)' ' (Y/N)'))).Trim() -match '^[sSyY]')
}
function Add-Informe([string] $titulo, [long] $total, $cosas) {
    $script:sobra += $total
    $script:apuntes.Add('') ; $script:apuntes.Add(('== {0}: {1}' -f $titulo, (Get-Tam $total)))
    foreach ($c in $cosas) { $script:apuntes.Add('   ' + (Get-Corto $c.FullName)) }
}
# many small files: shown by folder and deleted in one go
function Clear-Monton([string] $titulo, [string] $porque, $cosas) {
    $cosas = @($cosas | Where-Object { $_ })
    if (-not $cosas.Count) { return }
    $total = [long]0 ; $por = @{} ; $cuantos = @{}
    foreach ($f in $cosas) {
        $n = Get-Gasto $f.Length ; $total += $n
        $t = (Get-Corto $f.FullName) -split '[\\/]' ; $m = [Math]::Min($t.Count - 1, 4)
        if ($t[0] -eq 'metadata') { $m = [Math]::Min($t.Count - 1, 2) }
        $k = $t[0..($m - 1)] -join '\'
        $por[$k] = [long]$por[$k] + $n ; $cuantos[$k] = [int]$cuantos[$k] + 1
    }
    Add-Informe $titulo $total $cosas
    Write-Host ''
    Write-Host ('== {0}: {1}, {2} {3}' -f $titulo, (Get-Tam $total), $cosas.Count, (T 'archivos' 'files'))
    foreach ($l in $porque -split '\|') { Write-Host ('   ' + $l) }
    foreach ($e in @($por.GetEnumerator() | Sort-Object { -$_.Value })) { Write-Host ('   {0,9}  {1}  ({2} {3})' -f (Get-Tam $e.Value), $e.Key, $cuantos[$e.Key], (T 'archivos' 'files')) }
    if (-not (Test-Si (T '   Borrar este grupo?' '   Delete this group?'))) { Write-Host (T '   se queda' '   kept') ; return }
    $k = 0 ; $mal = 0
    foreach ($f in $cosas) {
        try {
            if ($f.IsReadOnly) { $f.IsReadOnly = $false }
            [System.IO.File]::Delete($f.FullName) ; $k++ ; $script:ganado += (Get-Gasto $f.Length) ; [void]$script:quitados.Add($f.FullName)
        } catch { $mal++ }
        if ($k % 500 -eq 0) { Write-Progress -Activity $titulo -Status ('{0} / {1}' -f $k, $cosas.Count) -PercentComplete ([Math]::Min(100, 100 * $k / $cosas.Count)) }
    }
    Write-Progress -Activity $titulo -Completed
    Add-Content -LiteralPath $diario -Value ('{0:yyyy-MM-dd HH:mm}  {1}: {2}  ({3})' -f (Get-Date), $titulo, $k, (Get-Tam $total)) -Encoding UTF8
    Write-Host ((T '   borrados {0}' '   deleted {0}') -f $k)
    if ($mal) { Write-Host ((T '   no he podido con {0}' '   {0} would not go') -f $mal) }
}
function Clear-Grupo([string] $titulo, [string] $porque, $cosas) {
    $cosas = @($cosas | Where-Object { $_ })
    if (-not $cosas.Count) { return }
    $pesos = @{} ; $total = [long]0
    foreach ($c in $cosas) { $n = Get-Peso $c ; $pesos[$c.FullName] = $n ; $total += $n }
    Add-Informe $titulo $total $cosas
    Write-Host ''
    Write-Host ('== {0}: {1}' -f $titulo, (Get-Tam $total))
    foreach ($l in $porque -split '\|') { Write-Host ('   ' + $l) }
    foreach ($c in @($cosas | Sort-Object { -$pesos[$_.FullName] } | Select-Object -First 12)) { Write-Host ('   {0,9}  {1}' -f (Get-Tam $pesos[$c.FullName]), (Get-Corto $c.FullName)) }
    if ($cosas.Count -gt 12) { Write-Host ((T '   ... y {0} mas, en {1}' '   ... and {0} more, in {1}') -f ($cosas.Count - 12), (Split-Path -Leaf $informe)) }
    if (Test-Si (T '   Borrar este grupo?' '   Delete this group?')) { $k = 0 ; foreach ($c in $cosas) { if (Remove-Cosa $c) { $k++ } } ; Write-Host ((T '   borrados {0}' '   deleted {0}') -f $k) } else { Write-Host (T '   se queda' '   kept') }
}

Write-Host ''
Write-Host (T "Mirando $Sd ..." "Looking at $Sd ...")
try { $dr = New-Object System.IO.DriveInfo ([System.IO.Path]::GetPathRoot($Sd)) ; Write-Host ((T 'Libres {0} de {1}' '{0} free of {1}') -f (Get-Tam $dr.AvailableFreeSpace), (Get-Tam $dr.TotalSize)) } catch { }
$todo = @(Get-ChildItem -LiteralPath $Sd -Recurse -Force -File -ErrorAction SilentlyContinue)
$arcade = Join-Sitio 'roms' 'arcade'

# 1. programs for other boards
$otras = @(Get-ChildItem -LiteralPath (Join-Sitio 'emu') -Directory -Force | Where-Object { $_.Name -match '^\d+$' -and $mias -notcontains $_.Name })
Clear-Grupo (T 'Emuladores para otras placas' 'Emulators for other boards') (T "La tuya solo lee $emus. Si actualizas pico-bootLoader pueden volver: pasa esto otra vez." "Yours only reads $emus. An update of pico-bootLoader can bring them back: run this again.") $otras

# 2. the extra programs' old names. Only the PiZero got them ready made
$mios = 'Gaelco_PSRAM', 'VideoSystem_PSRAM', 'Atari3_Vectoriales_PSRAM', 'Atari800_PSRAM', 'WonderSwan_PSRAM', 'Lynx_PSRAM',
        'AmstradCPC_PSRAM', 'Vectrex_PSRAM', 'Intellivision_PSRAM', 'Atari1_Centipede_PSRAM', 'Atari2600_PSRAM', 'Atari2_Gauntlet_PSRAM', 'Atari5200_PSRAM', 'Atari7800_PSRAM',
        'Buscador_PSRAM', 'Capcom1_Commando_PSRAM', 'Capcom2_StreetFighter_PSRAM', 'Clasicos_PSRAM', 'DataEast1_Karnov_PSRAM', 'DataEast2_BadDudes_PSRAM',
        'Irem1_KungFu_PSRAM', 'Irem2_RType_PSRAM', 'Jaleco1_CityConnection_PSRAM', 'Jaleco2_Astyanax_PSRAM', 'Kaneko_PSRAM', 
        'Konami1_Jackal_PSRAM', 'Konami2_CombatSchool_PSRAM', 'Konami3_Simpsons_PSRAM', 'Konami4_Tortugas_PSRAM', 'Konami5_GradiusII-III_PSRAM',
        'Laserdisc', 'MSX_PSRAM', 'Midway_PSRAM', 'Namco1_SuperPacMan_PSRAM', 'Namco2_RollingThunder_PSRAM', 'Nichibutsu_PSRAM',
        'Nintendo_PSRAM', 'SNK1_Ikari_PSRAM', 'SNK2_POW_PSRAM', 'Sega1_WonderBoy_PSRAM', 'Sega2_Shinobi_PSRAM', 'Seibu_TAD_PSRAM',
        'Seta_PSRAM', 'Taito1_ElevatorAction_PSRAM', 'Taito2_Gladiator_PSRAM', 'Taito3_Arkanoid_PSRAM', 'Taito4_Rambo_PSRAM', 'Taito5_LiquidKids_PSRAM',
        'Technos_PSRAM', 'Tecmo_PSRAM', 'Toaplan_PSRAM', 'UPL_PSRAM', 'Spectrum_50Hz_PSRAM', 'Spectrum_60Hz_PSRAM'
$viejos = @()
if ($mias -contains '7') { $viejos = @(Get-ChildItem -LiteralPath (Join-Sitio 'emu' '7') -File -Filter 'extra_*.uf2' | Where-Object { $mios -notcontains $_.BaseName.Substring(6) }) 
    $viejos += @(Get-ChildItem -LiteralPath (Join-Sitio 'emu' '7') -File -Filter '*.uf2' | Where-Object { $_.Name -match '_PSRAM-(obligatoria|opcional)\.uf2$' }) }
Clear-Grupo (T 'Programas extra de versiones anteriores' 'Extra programs of earlier versions') (T 'Llevan el nombre que tenian antes. Los de ahora se quedan.' 'They have the names of before. The present ones stay.') $viejos

# 3. images in the other boards' format. The .png only serves to make the other two, and
# without one of them the menu makes both again: so the pair goes together. When the boards
# chosen do not agree, all stay.
if ($formatos.Count -eq 1) {
    $si = '.' + $formatos[0] ; $no = if ($si -eq '.444') { '.555' } else { '.444' }
    $tiene = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
    foreach ($f in $todo) { if ($f.Extension -eq $si -and $f.Length -gt 4) { [void]$tiene.Add($f.FullName.Substring(0, $f.FullName.Length - 4)) } }
    # the emulators look for these to know whether the covers are there, whatever the board
    # (isArtWorkEnabled in pico_shared's menu.cpp)
    $testigos = 'D0E96F6B.444', '6A5A1E39.444', '56976261.444', '00A9001E.444', '599EAD9B.444', '084EE035.444', '00FAD8FD.444'
    $deMenu = @() ; $deFichas = @()
    $raizMenu = @((Join-Sitio 'emu' 'assets'), (Join-Sitio 'assets')) | ForEach-Object { $_ + [System.IO.Path]::DirectorySeparatorChar }
    $raizFichas = (Join-Sitio 'metadata') + [System.IO.Path]::DirectorySeparatorChar
    foreach ($f in $todo) {
        if ($f.Extension -ne $no -and $f.Extension -notmatch '^\.(png|jpg|jpeg)$') { continue }
        if (-not $tiene.Contains($f.FullName.Substring(0, $f.FullName.Length - $f.Extension.Length))) { continue }
        if (@($raizMenu | Where-Object { $f.FullName.StartsWith($_, [StringComparison]::OrdinalIgnoreCase) }).Count) { $deMenu += $f ; continue }
        if ($f.Extension -eq $no -and $testigos -notcontains $f.Name -and $f.FullName.StartsWith($raizFichas, [StringComparison]::OrdinalIgnoreCase)) {
            # Jose's builds of the Super Nintendo and Neo Geo emulators for the PiZero read the .555
            $sis = ($f.FullName.Substring($raizFichas.Length) -split '[\\/]')[0]
            if ($no -eq '.444' -or $sis -notmatch '^(SNES|neogeo)$') { $deFichas += $f }
        }
    }
    Clear-Monton (T 'Imagenes del menu para otras placas' 'Menu images for other boards') (T "Tu placa ensena las $si, y esas se quedan. Sobran las $no y los .png de los que salen.|Si reinstalas los archivos de la SD con updateAll pueden volver: pasa esto otra vez." "Your board shows the $si, and those stay. The $no and the .png they are made from can go.|Installing the SD card files again with updateAll can bring them back: run this again.") $deMenu
    Clear-Monton (T 'Caratulas de los juegos para otras placas' 'Covers of the games for other boards') (T "Lo mismo en la carpeta Metadata: se quedan las $si." "The same in the Metadata folder: the $si stay.") $deFichas
}

# 4. games without a program: no .uf2 of the board names their folder
$carpetas = @(foreach ($d in 'doom', 'duke3d', 'quake2', 'devilutionx', 'ORUN') { Join-Sitio 'roms' $d }) + @(Join-Sitio 'coleco')
$conocidas = '1941', '1942', '1943', '1943KAI', '3WONDERS', 'ALIBABA', 'ALTBEAST', 'AMIDAR', 'ANTEATER', 'AURAIL',
        'BAGMAN', 'BOMBJACK', 'BUBLBOBL', 'BUMPNJUMP', 'BURGERTIME', 'CAPTCOMM', 'CAWING', 'CIRCUSCHARLIE',
        'CONTRA', 'CRUSHROLLER', 'CWORLD2J', 'DANGSEED', 'DDRAGON', 'DDRAGON2', 'DDUX', 'DIGDUG', 'DINO', 'DLAIR',
        'DONKEYKONG', 'DONKEYKONG3', 'DONKEYKONGJR', 'DSPIRIT', 'DYNWAR', 'EYES', 'FANTASY', 'FFIGHT', 'FORGOTTN',
        'FROGGER', 'GALAGA', 'GALAGA88', 'GALAXIAN', 'GANBARE', 'GAPLUS', 'GHOULS', 'GOLDNAXE', 'GULUNPA', 'GYRUSS',
        'HELLFIRE', 'KNIGHTS', 'KOD', 'LADYBUG', 'LIFEFRCE', 'LIZARDWIZARD', 'MAPPY', 'MBOMBRD', 'MEGAMAN', 'MERCS',
        'MIA', 'MOONCRESTA', 'MRDO', 'MRTNT', 'MSPACMAN', 'MSWORD', 'MTWINS', 'NEMO', 'NIBBLER', 'OUTZONE',
        'PACMAN', 'PACMANIA', 'PANG3', 'PENGO', 'PHOENIX', 'PINBALLACTION', 'POKONYAN', 'POOYAN', 'PUNISHER', 'QAD',
        'QTONO2J', 'RASTAN', 'ROBOCOP', 'ROBOCOP2', 'ROCNROPE', 'SALAMAND', 'SCRAMBLE', 'SDI', 'SF2', 'SF2CE',
        'SF2HF', 'SFZCH', 'SHADOWLD', 'SLAMMAST', 'SPACEINVADERS', 'SPLATTER', 'STARFORCE', 'STRIDER', 'SUPERCOBRA',
        'THEGLOB', 'TIMEPILOT', 'TMNT', 'TOKIO', 'TOWEROFDRUAGA', 'TRUXTON', 'TURTLES', 'TUTANKHAM', 'UNSQUAD',
        'VANGUARD', 'VANVANCAR', 'VARTH', 'WB3', 'WILLOW', 'WOF', 'WOFCH', 'XEVIOUS', 'ZEROWING'
$json = Join-Path $PSScriptRoot 'arcades.json'
$lista = @()
if (Test-Path -LiteralPath $json) { $lista = Get-Content -LiteralPath $json -Raw -Encoding UTF8 | ConvertFrom-Json }
$carpetas += @($conocidas + @($lista | ForEach-Object { $_.carpeta }) | Sort-Object -Unique | ForEach-Object { Join-Path $arcade $_ })
$faltan = @($carpetas | Where-Object { Test-Path -LiteralPath $_ -PathType Container } | ForEach-Object { Get-Item -LiteralPath $_ -Force })
$uf2 = @($mias | ForEach-Object { Get-Programas $_ } | Sort-Object Length)
$latin1 = [System.Text.Encoding]::GetEncoding(28591)
if ($uf2.Count -and $faltan.Count) {
    $i = 0
    foreach ($u in $uf2) {
        $i++ ; Write-Progress -Activity (T 'Mirando que juegos conoce cada programa' 'Looking which games each program knows') -Status $u.Name -PercentComplete (100 * $i / $uf2.Count)
        try { $b = [System.IO.File]::ReadAllBytes($u.FullName) } catch { $faltan = @() ; break } # without reading them all there is no telling
        $n = [int][Math]::Floor($b.Length / 512) ; $c = New-Object byte[] ($n * 256) # 256 of each block of 512 count
        for ($k = 0 ; $k -lt $n ; $k++) { [System.Buffer]::BlockCopy($b, $k * 512 + 32, $c, $k * 256, 256) }
        $t = $latin1.GetString($c).ToLowerInvariant()
        $faltan = @($faltan | Where-Object { $t.IndexOf($_.Name.ToLowerInvariant(), [StringComparison]::Ordinal) -lt 0 })
        if (-not $faltan.Count) { break }
    }
    Write-Progress -Activity (T 'Mirando que juegos conoce cada programa' 'Looking which games each program knows') -Completed
    $faltan = @($faltan | Where-Object { @(Get-ChildItem -LiteralPath $_.FullName -Recurse -Force -File | Select-Object -First 1).Count })
    Clear-Grupo (T 'Juegos sin programa en tu placa' 'Games without a program for your board') (T "Ningun .uf2 de $emus nombra estas carpetas, asi que nada las abre. Van con sus ROM y sus partidas:|di que no si piensas instalar el programa." "No .uf2 in $emus names these folders, so nothing opens them. They go with their ROMs and saves:|say no if you mean to install the program.") $faltan
}

# 5. conversions cut short
Clear-Grupo (T 'Peliculas de laserdisc a medio convertir' 'Laserdisc films converted in part') (T 'Se quedan asi si se corta la conversion. No sirven.' 'What is left when a conversion is cut short. They are of no use.') @($todo | Where-Object { $_.Name -like '*.pld.part' })

# 6. original discs
$dld = 'CLIFFHGR', 'SUPERDQ', 'DLAIR2', 'MACH3', 'USVSTHEM', 'COBRAM3', 'SPACEACE', 'DLAIR'
$discos = @($todo | Where-Object { $_.Extension -match '^\.(chd|m2v|ogg)$' -and ($_.FullName -match '\.daphne[\\/]' -or $dld -contains $_.Directory.Name) })
Clear-Grupo (T 'Discos de laser originales' 'Original laser discs') (T 'La placa solo lee los .pld. Estos son los que se usan en el PC para hacerlos.' 'The board only reads the .pld. These are what the PC makes them from.') $discos

# 7. zips of other games in the extra programs' folders
function Get-Crcs([string] $ruta) { # the CRCs in a zip's index, or nothing if it cannot be read
    $crcs = @{}
    try {
        $fs = New-Object System.IO.FileStream($ruta, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
        try {
            $n = [int][Math]::Min($fs.Length, 262144) ; [void]$fs.Seek(-$n, [System.IO.SeekOrigin]::End) ; $b = New-Object byte[] $n ; $l = 0
            while ($l -lt $n) { $k = $fs.Read($b, $l, $n - $l) ; if ($k -le 0) { break } ; $l += $k }
        } finally { $fs.Close() }
        $t = $latin1.GetString($b) ; $marca = 'PK' + [char]1 + [char]2 ; $p = $t.IndexOf($marca, [System.StringComparison]::Ordinal)
        while ($p -ge 0 -and $p + 46 -le $n) { $crcs[[System.BitConverter]::ToUInt32($b, $p + 16).ToString('x8')] = $true ; $p = $t.IndexOf($marca, $p + 4, [System.StringComparison]::Ordinal) }
    } catch { }
    return $crcs
}
$porCarpeta = @{}
foreach ($j in $lista) { if (-not $porCarpeta.ContainsKey($j.carpeta)) { $porCarpeta[$j.carpeta] = @() } ; $porCarpeta[$j.carpeta] += $j }
$ajenos = @()
foreach ($c in $porCarpeta.Keys) {
    $d = Join-Path $arcade $c
    if (-not (Test-Path -LiteralPath $d)) { continue }
    $nombres = @{} ; $quiero = @{}
    foreach ($j in $porCarpeta[$c]) { foreach ($z in $j.zips.PSObject.Properties) { $nombres[$z.Name] = $true ; foreach ($x in $z.Value) { $quiero[$x] = $true } } }
    foreach ($f in @(Get-ChildItem -LiteralPath $d -File -Filter '*.zip')) {
        if ($nombres.ContainsKey($f.BaseName.ToLower())) { continue }
        $hay = Get-Crcs $f.FullName
        if ($hay.Count -and -not @($hay.Keys | Where-Object { $quiero.ContainsKey($_) }).Count) { $ajenos += $f }
    }
}
Clear-Grupo (T 'Zip de otro juego en la carpeta equivocada' 'Zips of another game in the wrong folder') (T 'Ni el nombre ni nada de lo que llevan dentro es del juego de esa carpeta.' 'Neither the name nor anything inside is of the game of that folder.') $ajenos

# 8. leftovers of Windows, of the Mac and of chkdsk
$basura = @(Get-ChildItem -LiteralPath $Sd -Directory -Force | Where-Object { $_.Name -match '^(\$RECYCLE\.BIN|RECYCLER|\.Trashes|\.Trash-\d+|\.Spotlight-V100|\.fseventsd|\.TemporaryItems|__MACOSX|FOUND\.\d+)$' })
$sueltos = @($todo | Where-Object { $_.Name -match '^(\._.*|\.DS_Store|Thumbs\.db|desktop\.ini|FILE\d{4}\.CHK)$' })
$sueltos = @($sueltos | Where-Object { $f = $_ ; -not @($basura | Where-Object { $f.FullName.StartsWith($_.FullName + [System.IO.Path]::DirectorySeparatorChar) }).Count })
Clear-Grupo (T 'Papelera y restos de Windows, Mac y chkdsk' 'Recycle bin and leftovers of Windows, Mac and chkdsk') (T 'La papelera y, en FOUND, los trozos sueltos que dejo una reparacion de disco.' 'The recycle bin and, in FOUND, the loose pieces that a disk repair left.') ($basura + $sueltos)

# 9. films in high quality
function Get-Ritmo([string] $ruta) { # the busiest stretches of a .pld, in KB a second. 0: not one of ours
    try {
        $fs = [System.IO.File]::OpenRead($ruta)
        try {
            $r = New-Object System.IO.BinaryReader($fs)
            if ($r.ReadUInt32() -ne 0x32444c50) { return 0 }
            $h = $r.ReadBytes(60)
            $fps = [BitConverter]::ToUInt32($h, 8) / [double][BitConverter]::ToUInt32($h, 12)
            $donde = [BitConverter]::ToUInt32($h, 32) ; $cuantas = [int][BitConverter]::ToUInt32($h, 36)
            [void]$fs.Seek($donde, [System.IO.SeekOrigin]::Begin)
            $k = $r.ReadBytes($cuantas * 12)
        } finally { $fs.Close() }
        $v = New-Object System.Collections.Generic.List[double]
        for ($i = 0 ; $i + 24 -le $k.Length ; $i += 12) {
            $f = [double][BitConverter]::ToUInt32($k, $i + 12) - [BitConverter]::ToUInt32($k, $i)
            if ($f -gt 0) { $v.Add(([double][BitConverter]::ToUInt32($k, $i + 16) - [BitConverter]::ToUInt32($k, $i + 4)) / $f * $fps / 1024) }
        }
        if (-not $v.Count) { return 0 }
        $v.Sort() ; return $v[[int][Math]::Floor($v.Count * 0.99)]
    } catch { return 0 }
}
$hq = @()
foreach ($f in @($todo | Where-Object { $_.Extension -eq '.pld' })) { if ((Get-Ritmo $f.FullName) -gt 800) { $hq += $f } }
if ($hq.Count) {
    $n = [long]0 ; foreach ($f in $hq) { $n += $f.Length }
    Write-Host ''
    Write-Host ((T '== Laserdisc en alta calidad: {0}' '== Laserdiscs in high quality: {0}') -f (Get-Tam $n))
    Write-Host (T '   En calidad normal ocupan entre la mitad y tres cuartos, y la tarjeta va mas holgada. Las que borres hay' '   In normal quality they take from half to three quarters, and are easier on the card. Those you delete have')
    Write-Host (T '   que convertirlas otra vez: lo hace Instalar_y_descargar.bat, ya en calidad normal.' '   to be converted again: Instalar_y_descargar.bat does it, in normal quality.')
    foreach ($f in $hq) {
        Write-Host ('   {0,9}  {1}' -f (Get-Tam $f.Length), (Get-Corto $f.FullName))
        if (Test-Si (T '              Borrarla para rehacerla?' '              Delete it, to make it again?')) { [void](Remove-Cosa $f) }
    }
}

# what takes most, and what is there twice: only to look at
Write-Host ''
Write-Host (T '== Lo que mas ocupa (esto solo lo ensena, no borra nada)' '== What takes most (only shown, nothing is deleted)')
$suma = @{}
foreach ($f in $todo) {
    if ($script:quitados.Contains($f.FullName) -or -not [System.IO.File]::Exists($f.FullName)) { continue }
    $t = (Get-Corto $f.FullName) -split '[\\/]'
    $m = [Math]::Min($t.Count - 1, 2)
    if ($t.Count -gt 3 -and $t[0] -eq 'roms' -and $t[1] -eq 'arcade') { $m = 3 }
    $k = if ($m -gt 0) { $t[0..($m - 1)] -join '\' } else { '\' }
    $suma[$k] = [long]$suma[$k] + $f.Length
}
foreach ($e in @($suma.GetEnumerator() | Sort-Object { -$_.Value } | Select-Object -First 20)) { Write-Host ('   {0,9}  {1}' -f (Get-Tam $e.Value), $e.Key) }

$iguales = @()
foreach ($g in @($todo | Where-Object { $_.Length -ge 1MB -and [System.IO.File]::Exists($_.FullName) } | Group-Object Length | Where-Object { $_.Count -gt 1 })) {
    foreach ($h in @($g.Group | Group-Object { (Get-FileHash -LiteralPath $_.FullName -Algorithm MD5).Hash } | Where-Object { $_.Count -gt 1 })) { $iguales += , $h.Group }
}
if ($iguales.Count) {
    Write-Host ''
    Write-Host (T '== Archivos repetidos. No los borro: a veces dos emuladores quieren el mismo.' '== Files there twice. They stay: sometimes two emulators want the same one.')
    foreach ($g in @($iguales | Sort-Object { -$_[0].Length } | Select-Object -First 15)) { Write-Host ('   {0,9}  {1}' -f (Get-Tam $g[0].Length), (($g | ForEach-Object { Get-Corto $_.FullName }) -join '  =  ')) }
}
Write-Host ''
if ($script:apuntes.Count) {
    try {
        $cab = @(((T 'Lo que la placa {0} no necesita en {1}. {2:yyyy-MM-dd HH:mm}' 'What board {0} does not need on {1}. {2:yyyy-MM-dd HH:mm}') -f $nombre, $Sd, (Get-Date)), ((T 'En total {0}.' '{0} in all.') -f (Get-Tam $script:sobra)))
        [System.IO.File]::WriteAllLines($informe, [string[]]($cab + $script:apuntes.ToArray()))
        Write-Host ((T 'Lo que le sobra a tu placa: {0}. La lista completa esta en extra\{1}' 'What your board does not need: {0}. The whole list is in extra\{1}') -f (Get-Tam $script:sobra), (Split-Path -Leaf $informe))
    } catch { Write-Host (T 'No he podido guardar la lista.' 'The list could not be saved.') }
} else { Write-Host (T 'No he encontrado nada que le sobre a tu placa.' 'There is nothing that your board does not need.') }
if ($Mirar) { Write-Host (T 'Solo he mirado: no se ha borrado nada.' 'Only looked: nothing was deleted.') } else { Write-Host ((T 'Liberados {0}.' '{0} freed.') -f (Get-Tam $script:ganado)) }
try { Write-Host ((T 'Libres ahora: {0}' 'Free now: {0}') -f (Get-Tam (New-Object System.IO.DriveInfo ([System.IO.Path]::GetPathRoot($Sd))).AvailableFreeSpace)) } catch { }
