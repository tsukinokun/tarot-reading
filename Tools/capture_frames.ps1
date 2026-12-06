# ゲームを起動して待ち、窓の中身を一定の間隔で PNG に連写して、起動したプロセスだけを止める（README の GIF 用）。
#
#   powershell -File Tools/capture_frames.ps1 -Exe bin\Debug\Tarot.exe -Cwd . -OutDir Logs\frames -Arg "--auto-flip" -Wait 12 -Seconds 10 -Fps 12
#
# PrintWindow（PW_RENDERFULLCONTENT）で撮るので、窓が他の窓の後ろにあっても撮れる。GIF にするのは Tools/make_gif.py。
param(
    [Parameter(Mandatory = $true)][string]$Exe,
    [Parameter(Mandatory = $true)][string]$Cwd,
    [Parameter(Mandatory = $true)][string]$OutDir,
    [string]$Arg = "",
    [double]$Wait = 12,
    [double]$Seconds = 10,
    [int]$Fps = 12
)

Add-Type -AssemblyName System.Drawing
if (-not ("TarotFrameCapture" -as [type])) {
    Add-Type @'
using System; using System.Runtime.InteropServices;
public class TarotFrameCapture {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
'@
}
# 高 DPI の画面でも、窓の実際のピクセル数で撮る
[TarotFrameCapture]::SetProcessDPIAware() | Out-Null

$Cwd = (Resolve-Path $Cwd).Path
if (-not [System.IO.Path]::IsPathRooted($OutDir)) { $OutDir = Join-Path (Get-Location).Path $OutDir }
New-Item -ItemType Directory -Force $OutDir | Out-Null
Get-ChildItem $OutDir -Filter "frame_*.png" | Remove-Item -Force

if ($Arg) {
    $p = Start-Process -FilePath $Exe -ArgumentList $Arg -WorkingDirectory $Cwd -PassThru
} else {
    $p = Start-Process -FilePath $Exe -WorkingDirectory $Cwd -PassThru
}
"pid=$($p.Id)"
Start-Sleep -Milliseconds ([int]($Wait * 1000))

try {
    $q = Get-Process -Id $p.Id -ErrorAction SilentlyContinue
    if (-not $q) { "process exited before the capture (exit code: $($p.ExitCode))"; exit 1 }
    $h = $q.MainWindowHandle
    if ($h -eq [IntPtr]::Zero) { "the process has no main window"; exit 1 }

    $r = New-Object TarotFrameCapture+RECT
    [TarotFrameCapture]::GetClientRect($h, [ref]$r) | Out-Null
    $interval = 1000.0 / $Fps
    $count = [int]($Seconds * $Fps)
    $clock = [System.Diagnostics.Stopwatch]::StartNew()
    for ($i = 0; $i -lt $count; $i++) {
        $bmp = New-Object System.Drawing.Bitmap $r.R, $r.B
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $dc = $g.GetHdc()
        # 1 = PW_CLIENTONLY, 2 = PW_RENDERFULLCONTENT（GPU で描いた中身も撮る）
        [TarotFrameCapture]::PrintWindow($h, $dc, 3) | Out-Null
        $g.ReleaseHdc($dc); $g.Dispose()
        $bmp.Save((Join-Path $OutDir ("frame_{0:D4}.png" -f $i)), [System.Drawing.Imaging.ImageFormat]::Png)
        $bmp.Dispose()
        # 撮るのに掛かった時間を差し引いて、間隔をそろえる
        $next = ($i + 1) * $interval
        $rest = $next - $clock.Elapsed.TotalMilliseconds
        if ($rest -gt 0) { Start-Sleep -Milliseconds ([int]$rest) }
    }
    "frames=$count size=$($r.R)x$($r.B) elapsed=$([int]$clock.Elapsed.TotalSeconds)s out=$OutDir"
} finally {
    Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
}
