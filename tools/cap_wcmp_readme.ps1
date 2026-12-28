# cap_wcmp_readme.ps1 - the README screenshots of demo_wcmp ( doc\img\demo_wcmp_parking.png / _mine.png ).
# Run it in the VM's console session ( PrintWindow needs the desktop ): a scheduled task with /IT running
#   powershell -NoProfile -ExecutionPolicy Bypass -File \\10.211.55.2\data_windows\hmskin\tools\cap_wcmp_readme.ps1
# It starts demo_wcmp itself at -Scale ( 1, the window the launchers open ), grabs the client area twice
# ( the parking tab, then a tap on the mine tab - 337,645 at scale 1, the fifth item's centre, times
# -Scale ) and stops it. -Hint gray is the engine's default text rendering ( HMSKIN_TEXT_HINT );
# -Hint cleartype asks for the fringes back, -Hint system follows the machine's font smoothing.
param([double]$Scale = 1, [string]$Hint = "gray", [string]$OutDir = "\\10.211.55.2\data_windows\hmskin\doc\img",
      [string]$Exe = "\\10.211.55.2\data_windows\hmskin\demo_wcmp\ARM64\Debug\demo_wcmp.exe")
Add-Type -AssemblyName System.Drawing
$sig = @'
[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdcBlt, uint nFlags);
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);
[DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr hWnd, out RECT lpRect);
[DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr hWnd, ref POINT lpPoint);
[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hWnd, uint Msg, IntPtr wParam, IntPtr lParam);
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
[StructLayout(LayoutKind.Sequential)] public struct POINT { public int X, Y; }
'@
Add-Type -MemberDefinition $sig -Name Win32 -Namespace Native
function Save-Client($path) {
  $p = Get-Process demo_wcmp -ErrorAction Stop
  $h = $p.MainWindowHandle
  $w = New-Object Native.Win32+RECT; $c = New-Object Native.Win32+RECT; $o = New-Object Native.Win32+POINT
  [Native.Win32]::GetWindowRect($h, [ref]$w) | Out-Null
  [Native.Win32]::GetClientRect($h, [ref]$c) | Out-Null
  [Native.Win32]::ClientToScreen($h, [ref]$o) | Out-Null
  $full = New-Object System.Drawing.Bitmap ($w.Right - $w.Left), ($w.Bottom - $w.Top)
  $g = [System.Drawing.Graphics]::FromImage($full)
  $hdc = $g.GetHdc()
  [Native.Win32]::PrintWindow($h, $hdc, 2) | Out-Null
  $g.ReleaseHdc($hdc)
  $x = $o.X - $w.Left; $y = $o.Y - $w.Top
  $client = $full.Clone((New-Object System.Drawing.Rectangle $x, $y, ($c.Right - $c.Left), ($c.Bottom - $c.Top)), $full.PixelFormat)
  $client.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
  "saved $path $($client.Width)x$($client.Height) ( window $($full.Width)x$($full.Height), client at $x,$y )"
  $client.Dispose(); $full.Dispose(); $g.Dispose()
}
Stop-Process -Name demo_wcmp -Force -ErrorAction SilentlyContinue
if ( $Hint -ne "system" ) { $env:HMSKIN_TEXT_HINT = $Hint } else { Remove-Item Env:HMSKIN_TEXT_HINT -ErrorAction SilentlyContinue }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$proc = Start-Process -FilePath $Exe -ArgumentList "$Scale" -PassThru
Start-Sleep -Milliseconds 2500
Save-Client "$OutDir\demo_wcmp_parking.png"
$p = Get-Process demo_wcmp -ErrorAction Stop
$h = $p.MainWindowHandle
$x = [int](337 * $Scale); $y = [int](645 * $Scale)
$lp = [IntPtr]($x -bor ($y -shl 16))
[Native.Win32]::PostMessage($h, 0x0201, [IntPtr]1, $lp) | Out-Null
Start-Sleep -Milliseconds 100
[Native.Win32]::PostMessage($h, 0x0202, [IntPtr]0, $lp) | Out-Null
Start-Sleep -Milliseconds 1200
Save-Client "$OutDir\demo_wcmp_mine.png"
Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
