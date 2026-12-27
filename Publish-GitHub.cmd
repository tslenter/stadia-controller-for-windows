@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1
set "GH_HOST=github.com"
set "REPO=tslenter/stadia-controller-for-windows"
set "WORK=%TEMP%\Stadia10-%RANDOM%-%RANDOM%"
set "ASK=Publish the public repository and release v1.0?"
set "ERR=Stopped. Check the last message. No forced updates."
set "DONE=Release v1.0 already exists."
echo 1. English
echo 2. Nederlands
choice /C 12 /D 1 /T 10 /M "Language / Taal"
if errorlevel 2 (
 set "ASK=Openbare repository en release v1.0 publiceren?"
 set "ERR=Gestopt. Controleer de laatste melding. Geen geforceerde updates."
 set "DONE=Release v1.0 bestaat al."
)
where git || goto fail
where gh || goto fail
gh auth status --hostname github.com >nul 2>&1 || gh auth login -h github.com -p https -w || goto fail
gh api user --jq .login | findstr /ix "tslenter" >nul || goto account
set "ROOT=%CD%"
powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; foreach($line in Get-Content 'Manifest.sha256'){if($line -notmatch '^([a-f0-9]{64})  ([a-z0-9_./-]+)$'){exit 1}; $src=$Matches[2];$sum=$Matches[1];if($src.Contains('..') -or $src.StartsWith('/') -or (Get-FileHash -LiteralPath $src).Hash -ne $sum){throw $src};$dst=Join-Path $env:WORK $src;[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dst))|Out-Null;Copy-Item -LiteralPath $src -Destination $dst}; Copy-Item Manifest.sha256 $env:WORK" || goto fail
cd /d "%WORK%" || goto fail
git init -b main || goto fail
git config core.autocrlf false
git config user.name tslenter
git config user.email tslenter@users.noreply.github.com
git config credential.helper ""
git config --add credential.helper "!gh auth git-credential"
git remote add origin "https://github.com/%REPO%.git" || goto fail
git add -A || goto fail
git --no-pager diff --cached --stat
echo https://github.com/%REPO%
choice /C YN /M "%ASK%"
if errorlevel 2 goto end
gh repo view "%REPO%" >nul 2>&1
if errorlevel 1 (
 gh repo create "%REPO%" --public --description "Stadia Controller for Windows - offline XInput setup for nRF52840. Requires Google's Bluetooth firmware." || goto fail
)
git ls-remote --exit-code origin refs/heads/main >nul
if errorlevel 3 goto fail
if errorlevel 2 goto new
if errorlevel 1 goto fail
git fetch origin main || goto fail
git reset --soft FETCH_HEAD || goto fail
git diff --cached --quiet HEAD -- && goto release
git rev-parse HEAD: | findstr /ix "b77df0bc72b32bddf666467e24dd6f3a83e0bc97" >nul || goto fail
git diff --cached --diff-filter=D --name-only | findstr /v /i "^downloads/" >nul && goto fail
git --no-pager diff --cached --stat
choice /C YN /M "Update existing main to 1.0 / Bestaande main bijwerken naar 1.0?"
if errorlevel 2 goto end
goto new
:new
git commit -m "Stadia Controller for Windows 1.0" || goto fail
git push -u origin main || goto fail
:release
gh release view v1.0 -R "%REPO%" >nul 2>&1
if not errorlevel 1 (
 echo %DONE%
 goto ok
)
git ls-remote --exit-code origin refs/tags/v1.0 >nul
if not errorlevel 2 goto fail
gh release create v1.0 -R "%REPO%" --target main --title "Stadia Controller for Windows 1.0" --notes-file RELEASE.md downloads\StadiaController-Windows-Setup-1.0.exe downloads\Stadia-XInput-nRF52840-1.0.uf2 downloads\SHA256SUMS || goto fail
:ok
echo https://github.com/%REPO%/releases/tag/v1.0
goto end
:account
echo gh auth switch -u tslenter
:fail
echo %ERR%
pause
exit /b 1
:end
pause
