# Original Redline artwork, all marks and numeral strokes drawn by hand.
# Run with PowerShell on Windows. Only Edge and System.Drawing required.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$out = Join-Path $root 'Plugins/PointBlankRange/Resources/Dock04'
$work = Join-Path $root 'Saved/RedlineRender'
New-Item -ItemType Directory -Force -Path $out,$work | Out-Null
$specs = [ordered]@{}
function Add-Icon($name,$x,$y,$w,$h,$view,$art) {
    $specs[$name] = @{rect=[Drawing.Rectangle]::new($x,$y,$w,$h); svg="<svg x='$x' y='$y' width='$w' height='$h' viewBox='0 0 $view'>$art</svg>"}
}
Add-Type -AssemblyName System.Drawing
Add-Icon Operator 0 0 200 400 '200 400' @'
<defs><path id="op" d="M100 4Q79 4 77 23L74 28V32H78L79 41H83L85 49L90 54V61L82 60L75 65L54 72Q44 76 41 90L35 123L31 136L30 146L21 181L17 186L14 201L16 216L21 221L26 218L28 204L32 211L35 207L33 192L31 186L47 157L50 144L53 138L61 112L64 143L61 166L57 169L58 183L53 198L48 229L43 231L41 257L44 260L42 276L38 286L39 304L34 327L34 362L29 376L18 386L17 395H53L57 390L56 374L64 342L69 317L70 302L76 286L78 270L88 245L98 213H100Z"/></defs>
<g fill="#08090b"><use href="#op"/><use href="#op" transform="translate(200 0) scale(-1 1)"/></g>
'@
Add-Icon Armor 200 0 192 192 '60 60' @'
<path fill="none" stroke="#d4d5d6" stroke-width="2.3" d="M4 27L11 19L14 6L21 5Q30 17 39 5L46 6L49 19L56 27L53 54H7ZM15 31H45M15 38H45"/>
'@
Add-Icon Brush 400 0 600 100 '300 50' @'
<path fill="white" d="M0 15L53 7L36 6L206 2L190 4L277 0L262 5L300 3L280 18L288 19L262 33L277 33L222 41L249 40L126 46L145 43L5 50L21 45L0 46L16 30ZM98 47L194 44L106 49ZM5 10L30 7L25 9Z"/>
'@
Add-Icon Wordmark 400 100 600 200 '150 50' @'
<g fill="#fff2df" transform="translate(70 4) skewX(-14)">
<path d="M0 0H6V11H9V0H15V30H9V17H6V30H0ZM17 0H29V6H23V12H28V17H23V24H29V30H17ZM31 0H37V30H31ZM54 10H48V6Q46 3 45 6V9L52 15Q54 17 54 21V25Q54 31 46 30Q39 30 39 25V20H45V24Q47 27 48 24V21L41 15Q39 13 39 10V6Q39 0 46 0Q54 0 54 6ZM55 0H71V6H66V30H60V6H55Z"/>
</g>
<g fill="#ff663f">
<path d="M4 5Q6 1 18 5Q35 12 9 23L26 36L22 37L6 27L5 35L2 34L3 25L1 22L4 20L6 9L3 11ZM9 9L7 19Q27 11 9 9Z" fill-rule="evenodd"/>
<path d="M22 27Q28 16 30 23L31 28L36 23L36 27Q29 37 27 26L22 30ZM28 15Q28 9 34 10Q34 14 28 15Z"/>
<path d="M33 24Q40 -3 45 6Q46 12 38 23Q35 40 38 43Q42 31 43 26L48 21L46 26Q38 58 34 43Q32 35 33 24ZM39 17L43 7Q41 7 39 17Z" fill-rule="evenodd"/>
<path d="M43 13L53 12L56 7L59 8L57 12L62 11L60 15L55 16L51 29L58 24Q59 28 49 34Q44 34 51 16L43 16Z"/>
</g>
'@
Add-Icon Cash 0 400 450 300 '150 100' @'
<defs><pattern id="paper" width="3" height="3" patternUnits="userSpaceOnUse"><rect width="3" height="3" fill="#b1b198"/><path d="M0 0L3 3M3 0L0 3" stroke="#606147" stroke-width=".5"/></pattern>
<g id="bundle">
<path fill="#565239" d="M0 0H99V56H0Z"/><path stroke="#d2cda5" d="M0 46H99M0 50H99M0 54H99"/>
<rect width="99" height="45" fill="#ded7ae"/><rect x="3" y="3" width="93" height="39" fill="url(#paper)" stroke="#494b39" stroke-width="2"/>
<ellipse cx="50" cy="22" rx="10" ry="13" fill="#464833"/><path fill="none" stroke="#444632" stroke-width="1.6" d="M7 11L10 8V14M13 8H17V14H13ZM20 8H24V14H20Z"/>
<path fill="#996539" d="M59 0H78V56H59Z"/><path fill="#ffe099" d="M59 0H78V45H59Z"/></g></defs>
<use href="#bundle" transform="translate(4 24) rotate(-12)"/><use href="#bundle" transform="translate(46 19) rotate(10)"/>
'@
Add-Icon Ledger 450 400 250 300 '100 120' @'
<defs><linearGradient id="leather"><stop stop-color="#082919"/><stop offset="1" stop-color="#416451"/></linearGradient></defs>
<g transform="translate(50 60) rotate(-12) translate(-35 -50)">
<rect x="2" y="2" width="70" height="100" rx="4" fill="#bba980"/>
<rect width="70" height="100" rx="4" stroke="#577e65" fill="url(#leather)"/>
<path stroke="#c3a366" fill="none" d="M7 7H63V93H7Z"/><path stroke="#061912" stroke-width="2" d="M6 1V99"/>
<path fill="#e7bd5e" d="M31 45L36 40L41 45L36 50Z"/>
</g>
'@
Add-Icon Phone 700 400 200 300 '80 120' @'
<defs><linearGradient id="screen" x2=".8" y2="1"><stop stop-color="#668393"/><stop offset=".43" stop-color="#213039"/><stop offset=".44" stop-color="#111518"/><stop offset="1" stop-color="#27393d"/></linearGradient></defs>
<g transform="translate(40 60) rotate(12) translate(-24 -49)">
<rect width="48" height="98" rx="7" stroke="#aaa894" fill="#141416"/>
<rect x="4" y="4" width="40" height="90" rx="4" fill="url(#screen)"/>
<path fill="none" stroke="#e4edf1" stroke-width="1.3" d="M10 30L12 28V36M19 36V28L15 33H21M23 30V31M23 34V35M26 28H30V36H26M26 32H30M33 28H37V32H33V36H37"/>
</g>
'@
Add-Icon Watch 900 400 200 300 '60 90' @'
<defs><pattern id="links" width="20" height="7" patternUnits="userSpaceOnUse"><rect width="20" height="6" fill="#b87e36"/><rect x="3" width="14" height="4" fill="#ffda89"/></pattern></defs>
<g transform="rotate(27 30 45)"><rect x="20" y="3" width="20" height="84" fill="url(#links)"/>
<circle cx="30" cy="45" r="20" stroke="#f6bf66" stroke-width="5" fill="#171617"/>
<path stroke="#fff5c9" stroke-width="3" fill="none" d="M21 51L30 45L36 48M30 30V33M30 57V60"/></g>
'@
$sheet = ($specs.Values.svg -join '')
Set-Content "$work/icons.html" "<!doctype html><style>*{margin:0;overflow:hidden}</style><svg width='1100' height='700'>$sheet</svg>"
$edge = "${env:ProgramFiles(x86)}/Microsoft/Edge/Application/msedge.exe"
$arg = @('--headless','--disable-gpu','--no-first-run','--disable-background-networking','--default-background-color=00000000','--window-size=1100,700', "--user-data-dir=`"$work/profile`"", "--screenshot=`"$work/sheet.png`"", ([uri]"$work/icons.html").AbsoluteUri)
Start-Process $edge -ArgumentList $arg -WindowStyle Hidden -Wait
$image = [Drawing.Bitmap]::FromFile("$work/sheet.png")
foreach ($name in $specs.Keys) {
    $icon = $image.Clone($specs[$name].rect,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $icon.Save("$out/$name.png",[Drawing.Imaging.ImageFormat]::Png)
    $icon.Dispose()
}
$image.Dispose()
