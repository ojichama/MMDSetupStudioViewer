# 本家ビューア（seq-build）を画面の後ろで動かし、連続撮影で絵を取る。
#   ref_shot.ps1 -Assets <フォルダ> -Model <モデル名> -Viewer <本家の exe> -Out <出力先> [-Skip 2.5] [-Count 3]
# 自分が起動したビューアだけを止める。ほかに動いているビューアには触らない。
param([string]$Assets, [string]$Model, [string]$Out, [double]$Skip = 2.5, [int]$Count = 3,
      [string]$Motion = 'dance.vmd',
      [string]$Viewer)
# -Assets: <Model>.pmx と <Motion> があるフォルダ。 -Out: 出力先のフォルダ（中身は消して作り直す）。
if (-not $Assets -or -not $Out -or -not $Model -or -not $Viewer) { 'usage: ref_shot.ps1 -Assets <folder> -Model <name> -Viewer <exe> -Out <folder>'; exit 64 }
$A = $Assets.TrimEnd([char]92)
$dir = $Out.TrimEnd([char]92)
New-Item -ItemType Directory -Force $dir | Out-Null
Remove-Item (Join-Path $dir 'f*.bmp'), (Join-Path $dir 'times.csv'), (Join-Path $dir 'state.txt') -Force -ErrorAction SilentlyContinue
$exe = $Viewer

$env:MIKUDANCESTUDIO_LIVE_PMX = "$A\$Model.pmx"
$env:MIKUDANCESTUDIO_LIVE_VMD = "$A\$Motion"
$env:MIKUDANCESTUDIO_VIEWER_SEQ = "$dir\"
$env:MIKUDANCESTUDIO_VIEWER_SEQ_COUNT = "$Count"
$env:MIKUDANCESTUDIO_VIEWER_SEQ_EVERY = '6'
$env:MIKUDANCESTUDIO_VIEWER_SEQ_SKIP = "$Skip"
$env:MIKUDANCESTUDIO_VIEWER_SEQ_EXIT = '1'
$env:MIKUDANCESTUDIO_VIEWER_STATE = "$dir\state.txt"

Add-Type @'
using System; using System.Runtime.InteropServices;
public class RefWin {
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int hh, uint flags);
}
'@
$p = Start-Process $exe -WorkingDirectory (Split-Path $exe) -PassThru
if ($null -eq $p) { 'could not start the viewer'; exit 1 }
$deadline = (Get-Date).AddSeconds(60)
$sent = $false
while (-not $p.HasExited -and (Get-Date) -lt $deadline) {
    Start-Sleep -Milliseconds 300
    $p.Refresh()
    if (-not $sent -and $p.MainWindowHandle -ne [IntPtr]::Zero) {
        # いちばん後ろへ（HWND_BOTTOM = 1、動かさない・大きさを変えない・前面にしない）
        [RefWin]::SetWindowPos($p.MainWindowHandle, [IntPtr]1, 0, 0, 0, 0, 0x0013) | Out-Null
        $sent = $true
        Start-Sleep -Seconds 10   # モデルの読み込みを待つ
        # 再生ボタン（WM_COMMAND 2082）。再生中だけ撮影される。
        [RefWin]::PostMessage($p.MainWindowHandle, 0x0111, [IntPtr]2082, [IntPtr]::Zero) | Out-Null
    }
}
if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; 'TIMEOUT: stopped the viewer' }
Get-ChildItem $dir | Select-Object Name, Length
if (Test-Path "$dir\times.csv") { Get-Content "$dir\times.csv" }
