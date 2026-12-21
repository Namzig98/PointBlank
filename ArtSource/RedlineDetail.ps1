# Original Redline masks and loot illustrations. Render SVG with the installed Edge.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$base=Split-Path $PSScriptRoot
$out=Join-Path $base 'Plugins/PointBlankRange/Resources/Dock04'
$work=Join-Path $base 'Saved/RedlineDetail'
New-Item -ItemType Directory -Force -Path $work | Out-Null
$specs=[ordered]@{}
function Add-Detail($name,$x,$y,$w,$h,$view,$art) {
    $specs[$name]=@{rect=[Drawing.Rectangle]::new($x,$y,$w,$h);svg="<svg x='$x' y='$y' width='$w' height='$h' viewBox='0 0 $view'>$art</svg>"}
}
Add-Detail Halo 0 0 512 512 '100 100' @'
<defs><radialGradient id="halo"><stop stop-color="white"/><stop offset=".36" stop-color="white" stop-opacity=".84"/><stop offset=".72" stop-color="white" stop-opacity=".32"/><stop offset="1" stop-color="white" stop-opacity="0"/></radialGradient></defs>
<rect width="100" height="100" fill="url(#halo)"/>
'@
Add-Detail Veil 512 0 512 512 '100 100' @'
<defs>
<linearGradient id="veil"><stop stop-color="#0b1016" stop-opacity=".96"/><stop offset=".52" stop-color="#11161b" stop-opacity=".92"/><stop offset=".79" stop-color="#15191c" stop-opacity=".84"/><stop offset=".96" stop-color="#121416" stop-opacity=".36"/><stop offset="1" stop-color="#0c1014" stop-opacity="0"/></linearGradient>
<filter id="grain"><feTurbulence type="fractalNoise" baseFrequency="1.7" numOctaves="2" stitchTiles="stitch"/></filter>
<linearGradient id="fade" x2="0" y2="100%"><stop stop-color="white" stop-opacity="0"/><stop offset=".13" stop-color="white"/><stop offset=".82" stop-color="white"/><stop offset="1" stop-color="white" stop-opacity="0"/></linearGradient>
<mask id="v"><rect width="100" height="100" fill="url(#fade)"/></mask></defs>
<g mask="url(#v)"><rect width="100" height="100" fill="url(#veil)"/><rect width="85" height="100" filter="url(#grain)" opacity=".047"/></g>
'@
Add-Detail Paint 1024 0 512 128 '256 64' @'
<defs><filter id="dry"><feTurbulence type="fractalNoise" baseFrequency=".07 .7" numOctaves="3" result="noise"/><feDisplacementMap in="SourceGraphic" in2="noise" scale="9" xChannelSelector="R" yChannelSelector="G"/></filter></defs>
<g fill="white" filter="url(#dry)"><path d="M5 39L18 23L8 22L115 13L226 5L198 10L253 8L233 19L248 19L219 32L231 33L206 39L99 48L114 46L7 59L21 49L3 50L14 36Z"/><path d="M3 24L138 8L32 23ZM30 59L225 37L169 48L193 44Z"/></g>
'@
Add-Detail Passport 1024 128 196 256 '98 128' @'
<defs><linearGradient id="hide"><stop stop-color="#542028"/><stop offset=".1" stop-color="#a14439"/><stop offset=".19" stop-color="#712430"/><stop offset="1" stop-color="#471829"/></linearGradient></defs>
<g transform="rotate(12 49 64)"><rect x="14" y="18" width="72" height="100" rx="4" fill="#c3ab8f"/><rect x="11" y="13" width="72" height="102" rx="4" fill="url(#hide)" stroke="#d18763"/>
<g fill="none" stroke="#e4bc76" stroke-width="2"><circle cx="49" cy="60" r="15"/><ellipse cx="49" cy="60" rx="7" ry="15"/><path d="M34 60H64M36 53H62M36 67H62M28 33H70M32 38H66M37 90H61M43 97H55"/></g></g>
'@
Add-Detail Drive 1220 128 220 220 '110 110' @'
<defs><linearGradient id="steel"><stop stop-color="#626368"/><stop offset=".3" stop-color="#fffbe6"/><stop offset=".7" stop-color="#c4cbd1"/><stop offset="1" stop-color="#666e76"/></linearGradient></defs>
<g transform="rotate(35 55 55)"><path d="M39 34V9H71V34Z" fill="url(#steel)"/><path d="M44 17H51M59 17H66" stroke="#202326" stroke-width="6"/><rect x="33" y="32" width="44" height="67" rx="9" fill="#181a1d" stroke="#83868c" stroke-width="3"/><path d="M34 45H76M34 83H76" stroke="#d89a45" stroke-width="6"/><path d="M48 63H62" stroke="#9fe1cc" stroke-width="4"/></g>
'@
Add-Detail Ingot 0 512 320 164 '160 82' @'
<path fill="#85868d" d="M4 43L98 5L155 30L150 54L54 79L5 63Z"/><path fill="url(#steel)" d="M8 42L97 7L149 29L55 59Z"/><path fill="#42434b" d="M55 59L149 29L150 54L54 79Z"/><path d="M37 39L91 20M57 41L113 22M54 60L149 30" stroke="#fffbea" stroke-width="3"/>
'@
Add-Detail Cigars 320 512 320 164 '160 82' @'
<defs><linearGradient id="wrap" x2="0" y2="100%"><stop stop-color="#341915"/><stop offset=".3" stop-color="#ce8752"/><stop offset=".68" stop-color="#713422"/><stop offset="1" stop-color="#31140a"/></linearGradient>
<g id="stick"><rect width="132" height="20" rx="10" fill="url(#wrap)"/><path d="M22 1V19M46 1V19" stroke="#f7cf7f" stroke-width="4"/><circle cx="34" cy="10" r="9" fill="#932526" stroke="#f8d981" stroke-width="2"/><path d="M30 10H38" stroke="#ffdb97" stroke-width="5"/></g></defs>
<g transform="translate(8 23) rotate(-9)"><use href="#stick"/><use href="#stick" y="19"/><use href="#stick" y="38"/></g>
'@
Add-Detail Sapphire 640 512 192 192 '96 96' @'
<path d="M6 37L25 17L70 14L91 33L55 86Z" fill="#1650a8" stroke="#89e7ff" stroke-width="2"/>
<path d="M6 37L34 40L55 86ZM70 14L63 40L91 33Z" fill="#72c6ff"/><path d="M34 40L63 40L55 86ZM25 17L34 40L6 37Z" fill="#0a2e7d"/>
<path d="M25 17L70 14L63 40L34 40Z" fill="#479df2"/><path d="M6 37L34 40L63 40L91 33M25 17L34 40L55 86L63 40L70 14" stroke="#baf5ff" fill="none"/><path d="M24 3L27 15L40 17L27 20L24 33L21 20L9 17L21 15Z" fill="white"/>
'@
Add-Detail Chip 832 512 192 192 '96 96' @'
<g transform="rotate(-14 48 48)"><rect x="12" y="12" width="72" height="72" rx="5" fill="#164c47" stroke="#99afa1"/><path d="M12 13H84M12 83H84" stroke="#f7ca71" stroke-width="8" stroke-dasharray="5 4"/><path d="M13 24H24L36 38M13 42H23L45 64V80M84 31H70L56 45M80 70H69L60 50" fill="none" stroke="#b1cd87" stroke-width="2"/><rect x="27" y="26" width="43" height="43" fill="#121419" stroke="url(#steel)" stroke-width="3"/><rect x="35" y="34" width="27" height="27" fill="#cd9658" stroke="#ffdf86"/></g>
'@
Add-Detail Freight 1024 512 300 228 '150 114' @'
<g transform="rotate(-7 75 57)"><rect x="8" y="20" width="134" height="83" rx="10" fill="#252e33" stroke="#848587" stroke-width="3"/><path d="M55 20V10H95V20M12 50H139" fill="none" stroke="#101318" stroke-width="8"/><path d="M15 28H135M15 56H135M12 95H138" stroke="#686d6b" stroke-width="3"/><path d="M26 20V102M124 20V102" stroke="#0f1619" stroke-width="11"/><path d="M26 41V63M124 41V63" stroke="#f0a448" stroke-width="11"/><path d="M56 71H95M56 78H80" stroke="#b1b5a9" stroke-width="4"/></g>
'@
Add-Detail Jewels 1324 512 200 220 '100 110' @'
<path d="M6 12Q10 52 50 60Q90 52 94 12" fill="none" stroke="#ba7429" stroke-width="7"/><path d="M6 11Q10 51 50 59Q90 51 94 11" fill="none" stroke="#ffe38b" stroke-width="6" stroke-dasharray="4 3"/><path d="M50 52L73 76L50 100L27 76Z" fill="#158a82" stroke="#f8c263" stroke-width="6"/><path d="M50 60L38 76L50 87Z" fill="#aefce4"/>
'@
Add-Detail Badge 0 720 260 180 '130 90' @'
<g transform="rotate(-8 65 45)"><rect x="8" y="10" width="114" height="70" rx="6" fill="#e4dbc6"/><path d="M8 22H122" stroke="#27827b" stroke-width="12"/><rect x="17" y="35" width="33" height="35" fill="#475961"/><circle cx="33" cy="47" r="8" fill="#c0bfb0"/><path d="M21 70Q33 42 46 70" fill="#c0bfb0"/><path d="M60 40H108M60 50H92M60 65H111" stroke="#5d6567" stroke-width="5"/></g>
'@
Add-Detail Seal 260 720 200 200 '100 100' @'
<g transform="rotate(18 50 50)"><path d="M28 47V28C28 0 72 0 72 28V47" stroke="url(#steel)" stroke-width="10" fill="none"/><rect x="14" y="40" width="72" height="52" rx="7" fill="#ebb350" stroke="#99672c" stroke-width="3"/><path stroke="#241e19" stroke-width="4" stroke-dasharray="2 2 5 2" d="M24 64H76M24 69H76M24 74H76"/></g>
'@
$sheet = ($specs.Values.svg -join '')
Set-Content "$work/icons.html" "<!doctype html><style>*{margin:0;overflow:hidden}</style><svg width='1536' height='928'>$sheet</svg>"
$edge = "${env:ProgramFiles(x86)}/Microsoft/Edge/Application/msedge.exe"
$arg = @('--headless','--disable-gpu','--no-first-run','--disable-background-networking','--default-background-color=00000000','--window-size=1536,928', "--user-data-dir=`"$work/profile`"", "--screenshot=`"$work/sheet.png`"", ([uri]"$work/icons.html").AbsoluteUri)
Start-Process $edge -ArgumentList $arg -WindowStyle Hidden -Wait
$image = [Drawing.Bitmap]::FromFile("$work/sheet.png")
foreach ($name in $specs.Keys) {
    $icon = $image.Clone($specs[$name].rect,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $icon.Save("$out/$name.png",[Drawing.Imaging.ImageFormat]::Png)
    $icon.Dispose()
}
$image.Dispose()
