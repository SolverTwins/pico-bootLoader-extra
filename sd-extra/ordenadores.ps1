# Amstrad CPC, MSX, Atari 2600, 5200 y 7800, Vectrex, Intellivision, Neo Geo Pocket, Atari 800, WonderSwan y Lynx: copia tus juegos,
# las ROM de las maquinas y las caratulas desde BOBwin (roms\amstradcpc, roms\msx2,
# roms\vectrex..., bios) y MAME (cpc464.zip, fmpac.zip, vectrex.zip, intv.zip...).
# No descarga nada y no toca tus carpetas. Lo llama extra.ps1.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -TypeDefinition @'
public static class HcCrc {
    static uint[] t;
    public static string Of(byte[] d) {
        if (t == null) { t = new uint[256]; for (uint i = 0; i < 256; i++) { uint v = i; for (int k = 0; k < 8; k++) v = (v & 1) != 0 ? (v >> 1) ^ 0xEDB88320u : v >> 1; t[i] = v; } }
        uint r = 0xFFFFFFFFu;
        foreach (byte b in d) r = (r >> 8) ^ t[(r ^ b) & 255];
        return (~r).ToString("X8");
    }
}
'@
$script:hayImagen = $false
try {
    Add-Type -AssemblyName System.Drawing
    Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System.Drawing; using System.Drawing.Drawing2D; using System.IO;
public static class HcImg {
    public static byte[] To444(string f) {
        using (Image i = Image.FromFile(f)) {
            double k = System.Math.Min(120.0 / i.Width, 160.0 / i.Height);
            int w = System.Math.Max(8, (int)(i.Width * k) & ~7), h = System.Math.Max(8, (int)(i.Height * k) & ~1);
            using (Bitmap b = new Bitmap(w, h)) {
                using (Graphics g = Graphics.FromImage(b)) {
                    g.Clear(Color.Black); g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                    g.DrawImage(i, new Rectangle(0, 0, w, h));
                }
                MemoryStream o = new MemoryStream();
                o.WriteByte((byte)w); o.WriteByte(0); o.WriteByte((byte)h); o.WriteByte(0);
                for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { Color c = b.GetPixel(x, y); int v = (c.R >> 4) << 8 | (c.G >> 4) << 4 | c.B >> 4; o.WriteByte((byte)v); o.WriteByte((byte)(v >> 8)); }
                return o.ToArray();
            }
        }
    }
}
'@
    $script:hayImagen = $true
} catch { Write-Host 'Sin System.Drawing: las caratulas no se convierten.' }

function Get-Llano([string] $t) { # la letra del menu solo tiene ASCII
    if (-not $t) { return '' }
    $n = $t.Normalize([System.Text.NormalizationForm]::FormD) -replace '\p{Mn}', ''
    $n = $n -replace '[\u2018\u2019]', "'" -replace '[\u201c\u201d]', '"' -replace '[\u2013\u2014]', '-' -replace '\u2026', '...'
    return (($n -replace '[<>&]', ' ') -replace '[^\x20-\x7e]', ' ' -replace ' {2,}', ' ').Trim()
}
function Save-Ficha([string] $tipo, [byte[]] $datos, $juego, [string] $carpeta) {
    if (-not $juego) { return $false }
    $crc = [HcCrc]::Of($datos)
    $corto = @{ A2600 = 'A26' ; A5200 = 'A52' ; A7800 = 'A78'; VECTREX = 'VEC' ; A800 = 'A80' ; WSWAN = 'WSW' } # como las llama su programa
    $meta = Join-Path (Join-Path $raiz 'Metadata') $(if ($corto.ContainsKey($tipo)) { $corto[$tipo] } else { $tipo })
    $d = Join-Path (Join-Path $meta 'descr') $crc.Substring(0, 1)
    $f = Join-Path $d ($crc + '.txt')
    if (-not (Test-Path -LiteralPath $f)) {
        New-Item -ItemType Directory -Force -Path $d | Out-Null
        $x = '<game>'
        foreach ($e in 'name', 'desc', 'rating', 'releasedate', 'developer', 'genre', 'players') { $x += "<$e>" + (Get-Llano $juego.SelectSingleNode($e).InnerText) + "</$e>`n" }
        [System.IO.File]::WriteAllText($f, $x + '</game>', [System.Text.Encoding]::ASCII)
    }
    $i = Join-Path (Join-Path (Join-Path $meta 'images') '160') $crc.Substring(0, 1)
    $g = Join-Path $i ($crc + '.444')
    if ($script:hayImagen -and -not (Test-Path -LiteralPath $g)) {
        $n = $juego.SelectSingleNode('image')
        if ($n -and $n.InnerText) {
            $o = Join-Path $carpeta (($n.InnerText -replace '^\./', '') -replace '/', [System.IO.Path]::DirectorySeparatorChar)
            if (Test-Path -LiteralPath $o) {
                try {
                    $b = [HcImg]::To444($o)
                    New-Item -ItemType Directory -Force -Path $i | Out-Null
                    [System.IO.File]::WriteAllBytes($g, $b)
                } catch { Write-Host "  sin caratula: $o" }
            }
        }
    }
    return $true
}
function Save-Juego([string] $tipo, [string] $destino, [string] $nombre, [byte[]] $datos, $juego, [string] $carpeta) {
    New-Item -ItemType Directory -Force -Path $destino | Out-Null
    $f = Join-Path $destino $nombre
    if (-not (Test-Path -LiteralPath $f) -or (Get-Item -LiteralPath $f).Length -ne $datos.Length) { [System.IO.File]::WriteAllBytes($f, $datos) }
    [void](Save-Ficha $tipo $datos $juego $carpeta)
    $script:nj++
}
function Copy-Sistema([string] $tipo, [string] $origen, [string[]] $ext) {
    Write-Host "Copiando juegos de $tipo desde $origen"
    $script:nj = 0
    $lista = @{}
    $gl = Join-Path $origen 'gamelist.xml'
    if (Test-Path -LiteralPath $gl) {
        try {
            $x = New-Object System.Xml.XmlDocument ; $x.Load($gl)
            foreach ($j in $x.SelectNodes('//game')) {
                $p = $j.SelectSingleNode('path') ; if (-not $p) { continue }
                $n = [System.IO.Path]::GetFileName(($p.InnerText -replace '\\', '/')).ToLower()
                $lista[$n] = $j
                if ($n.EndsWith('.m3u')) { # sus discos
                    $m = Join-Path $origen ($p.InnerText -replace '^\./', '')
                    if (Test-Path -LiteralPath $m) { foreach ($l in [System.IO.File]::ReadAllLines($m)) { if ($l.Trim()) { $lista[[System.IO.Path]::GetFileName($l.Trim()).ToLower()] = $j } } }
                }
            }
        } catch { Write-Host "  no puedo leer $gl" }
    }
    $sitios = @(@{ de = $origen ; a = '' })
    foreach ($d in Get-ChildItem -LiteralPath $origen -Directory) { if (@('snaps', 'marquees', 'other', 'gx4000', 'media', 'images', 'videos') -notcontains $d.Name.ToLower()) { $sitios += @{ de = $d.FullName ; a = $d.Name.TrimStart('#') } } }
    $siete = Join-Path (Join-Path $PSScriptRoot '7zip') '7zr.exe'
    if ($env:SIETE) { $siete = $env:SIETE }
    foreach ($s in $sitios) {
        $destino = Join-Path (Join-Path $raiz 'roms') $tipo
        if ($s.a) { $destino = Join-Path $destino $s.a }
        foreach ($f in Get-ChildItem -LiteralPath $s.de -File) {
            $e = $f.Extension.ToLower() ; $j = $lista[$f.Name.ToLower()]
            try {
                if ($ext -contains $e) { Save-Juego $tipo $destino $f.Name ([System.IO.File]::ReadAllBytes($f.FullName)) $j $origen }
                elseif ($e -eq '.zip' -or $e -eq '.7z') {
                    $t = Join-Path ([System.IO.Path]::GetTempPath()) ('hc_' + [guid]::NewGuid().ToString('N'))
                    New-Item -ItemType Directory -Path $t | Out-Null
                    try {
                        if ($e -eq '.zip') { [System.IO.Compression.ZipFile]::ExtractToDirectory($f.FullName, $t) }
                        else { & $siete x -y "-o$t" $f.FullName | Out-Null ; if ($LASTEXITCODE -ne 0) { throw '7zr no lo abre' } }
                        $son = @(Get-ChildItem -LiteralPath $t -Recurse -File | Where-Object { $ext -contains $_.Extension.ToLower() } | Sort-Object Name)
                        foreach ($q in $son) {
                            $n = $f.BaseName + $q.Extension.ToLower()
                            if ($son.Count -gt 1) { $n = $q.BaseName + $q.Extension.ToLower() }
                            Save-Juego $tipo $destino $n ([System.IO.File]::ReadAllBytes($q.FullName)) $j $origen
                        }
                    } finally { Remove-Item -LiteralPath $t -Recurse -Force }
                }
            } catch { Write-Host ('  {0}: {1}' -f $f.Name, $_.Exception.Message) }
        }
    }
    Write-Host "  $($script:nj) archivos de $tipo en la tarjeta."
}
function Copy-DeZip([string] $zip, [string] $dentro, [string] $destino) {
    if ((Test-Path -LiteralPath $destino) -or -not (Test-Path -LiteralPath $zip)) { return }
    $z = [System.IO.Compression.ZipFile]::OpenRead($zip)
    try {
        $e = $z.Entries | Where-Object { $_.FullName -eq $dentro } | Select-Object -First 1
        if ($e) {
            $s = $e.Open() ; $m = New-Object System.IO.MemoryStream
            try { $s.CopyTo($m) } finally { $s.Dispose() }
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $destino) | Out-Null
            [System.IO.File]::WriteAllBytes($destino, $m.ToArray())
            Write-Host ('  ' + (Split-Path -Leaf $destino))
        }
    } finally { $z.Dispose() }
}
# Atari 800, WonderSwan y Lynx: las listas de software de MAME (a800\*.zip, wswan\*.zip, lynx\*.zip...) tienen
# nombres cortos: se copian con el titulo entero (listas_mame.txt)
function Copy-Listas([string] $b) {
    $f = Join-Path $PSScriptRoot 'listas_mame.txt'
    if (-not (Test-Path -LiteralPath $f)) { return }
    $cuantos = @{}
    foreach ($l in [System.IO.File]::ReadAllLines($f)) {
        $q = $l -split '\|' ; if ($q.Count -ne 4) { continue }
        $o = Join-Path (Join-Path $b $q[0]) ($q[2] + '.zip')
        if (-not (Test-Path -LiteralPath $o)) { continue }
        $d = Join-Path (Join-Path $raiz 'roms') ($q[1] -replace '/', [System.IO.Path]::DirectorySeparatorChar)
        $n = Join-Path $d ($q[3] + '.zip')
        if (-not (Test-Path -LiteralPath $n)) {
            New-Item -ItemType Directory -Force -Path $d | Out-Null
            # el mismo juego, de otra coleccion: "Titulo (USA, Europe).lnx"
            if (@(Get-ChildItem -LiteralPath $d -File | Where-Object { $_.BaseName -eq $q[3] -or $_.Name.StartsWith($q[3] + ' (', [System.StringComparison]::OrdinalIgnoreCase) }).Count) { continue }
            Copy-Item -LiteralPath $o -Destination $n
            $cuantos[$q[1]] = 1 + $cuantos[$q[1]]
        }
    }
    foreach ($k in $cuantos.Keys) { Write-Host ('  {0}: {1} juegos de las listas de MAME' -f $k, $cuantos[$k]) }
}
function Copy-Ordenadores([string] $carpeta) {
    $bios = Join-Path $raiz 'BIOS'
    foreach ($b in @($carpeta, (Join-Path $carpeta 'ROMS'), (Join-Path $carpeta 'roms'), (Join-Path $carpeta 'bios'))) {
        if (-not (Test-Path -LiteralPath $b)) { continue }
        $z = Join-Path $b 'cpc464.zip'
        Copy-DeZip $z 'cpc6128/cpc6128.rom' (Join-Path (Join-Path $bios 'CPC') 'cpc6128.rom')
        Copy-DeZip $z 'cpc6128/cpcados.rom' (Join-Path (Join-Path $bios 'CPC') 'cpcados.rom')
        Copy-DeZip (Join-Path (Join-Path $b 'msx1_cart') 'fmpac.zip') 'fmpac.rom' (Join-Path (Join-Path $bios 'MSX') 'FMPAC.ROM')
        foreach ($n in 'MSX.ROM', 'MSX2.ROM', 'MSX2EXT.ROM', 'MSX2P.ROM', 'MSX2PEXT.ROM', 'PANASONICDISK.rom') {
            $o = Join-Path $b $n ; $d = Join-Path (Join-Path $bios 'MSX') $n
            if ((Test-Path -LiteralPath $o) -and -not (Test-Path -LiteralPath $d)) {
                New-Item -ItemType Directory -Force -Path (Split-Path -Parent $d) | Out-Null
                Copy-Item -LiteralPath $o -Destination $d ; Write-Host "  $n"
            }
        }
    }
    # consolas: sus ROM internas, si las tienes en BOBwin o en MAME
    foreach ($b in @($carpeta, (Join-Path $carpeta 'ROMS'), (Join-Path $carpeta 'roms'), (Join-Path $carpeta 'bios'))) {
        if (-not (Test-Path -LiteralPath $b)) { continue }
        foreach ($n in 'exec.bin', 'grom.bin', '5200.rom', 'vectrex.rom', 'ecs.bin', 'sp0256-012.bin') {
            $o = Join-Path $b $n ; $d = Join-Path $bios $n
            if ((Test-Path -LiteralPath $o) -and -not (Test-Path -LiteralPath $d)) {
                New-Item -ItemType Directory -Force -Path $bios | Out-Null
                Copy-Item -LiteralPath $o -Destination $d ; Write-Host "  $n"
            }
        }
        Copy-DeZip (Join-Path $b 'vectrex.zip') 'exec_rom.bin' (Join-Path $bios 'vectrex.rom')
        foreach ($n in 'exec.bin', 'grom.bin') { Copy-DeZip (Join-Path $b 'intv.zip') $n (Join-Path $bios $n) }
        Copy-DeZip (Join-Path $b 'intv.zip') 'ro-3-9503-003.u21' (Join-Path $bios 'grom.bin')
        foreach ($z in 'intv_voice.zip', 'intv.zip') { Copy-DeZip (Join-Path $b $z) 'sp0256-012.bin' (Join-Path $bios 'sp0256-012.bin') }
        foreach ($n in 'ecs_rom.20', 'ecs_rom.70', 'ecs_rom.e0') { Copy-DeZip (Join-Path $b 'intv_ecs.zip') $n (Join-Path $bios $n) }
        $o = Join-Path $b 'a800xl.zip' ; $d = Join-Path $bios 'a800xl.zip'
        if ((Test-Path -LiteralPath $o) -and -not (Test-Path -LiteralPath $d)) { New-Item -ItemType Directory -Force -Path $bios | Out-Null ; Copy-Item -LiteralPath $o -Destination $d ; Write-Host '  a800xl.zip' }
        Copy-Listas $b
    }
    foreach ($s in @(@('CPC', 'amstradcpc', @('.dsk', '.sna')), @('MSX', 'msx2', @('.rom', '.mx1', '.mx2', '.dsk')),
                     @('A2600', 'atari2600', @('.a26', '.bin')), @('A5200', 'atari5200', @('.a52', '.bin', '.car')), @('A7800', 'atari7800', @('.a78')),
                     @('VECTREX', 'vectrex', @('.vec', '.bin', '.gam')), @('INTV', 'intellivision', @('.int', '.bin', '.rom', '.itv')),
                     @('NGP', 'ngpc', @('.ngp', '.ngc')), @('LYNX', 'lynx', @('.lnx', '.lyx')), @('WSWAN', 'wonderswan', @('.ws')), @('WSWAN', 'wonderswancolor', @('.wsc')), @('A800', 'atari800', @('.xex', '.atr', '.car')), @('NGP', 'ngp', @('.ngp', '.ngc')))) {
        foreach ($p in @((Join-Path (Join-Path $carpeta 'roms') $s[1]), (Join-Path $carpeta $s[1]))) {
            if (Test-Path -LiteralPath $p) { Copy-Sistema $s[0] $p $s[2] ; break }
        }
    }
}
