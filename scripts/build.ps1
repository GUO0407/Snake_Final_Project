param(
    [ValidateSet('Windows', 'Web', 'Test')]
    [string]$Target = 'Windows'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location -LiteralPath $root
try {
    $scratch = Join-Path $root 'build'
    New-Item -ItemType Directory -Force -Path $scratch | Out-Null
    $warnings = @('-std=c11', '-Wall', '-Wextra', '-Wpedantic', '-Werror')
    # The game model tests run with GCC alone, before the graphics and web tools are needed.
    if ($Target -eq 'Test') {
        $test = Join-Path $scratch 'game_test.exe'
        & gcc @warnings -Isrc src/game.c tests/game_test.c -o $test
        if ($LASTEXITCODE -ne 0) { throw 'Core test compilation failed.' }
        & $test
        if ($LASTEXITCODE -ne 0) { throw 'Core tests failed.' }
        return
    }

    # [Self-authored] Release work pinned the Raylib and Emscripten tools and prepared both build targets.
    $tools = Join-Path $root '.tools'
    $raylibRoot = Join-Path $tools 'raylib-5.5'
    $raylib = Join-Path $raylibRoot 'src'
    # Keep the packaged builds on the same Raylib release and verify the archive before extracting it.
    if (!(Test-Path -LiteralPath (Join-Path $raylib 'raylib.h'))) {
        $archive = Join-Path $tools 'raylib.zip'
        $sha256 = '00E8A7C85F7A5221E56EE8E4E1C6642B773EAE73D29379A91C8AC5149E803F42'
        New-Item -ItemType Directory -Force -Path $tools | Out-Null
        if (!(Test-Path -LiteralPath $archive) -or (Get-FileHash -LiteralPath $archive).Hash -ne $sha256) {
            Curl.exe -fsSL 'https://codeload.github.com/raysan5/raylib/zip/refs/tags/5.5' -o $archive
            if ($LASTEXITCODE -ne 0) { throw 'Raylib download failed.' }
        }
        if ((Get-FileHash -LiteralPath $archive).Hash -ne $sha256) { throw 'Raylib checksum mismatch.' }
        Expand-Archive -LiteralPath $archive -DestinationPath $tools -Force
    }

    # [Use of AI] Codex also assisted with preparing the native and browser builds.
    $out = Join-Path $root "dist/$($Target.ToLowerInvariant())"
    $gameSources = @(Get-ChildItem -LiteralPath src -Filter '*.c' | ForEach-Object Name)
    $gameSources = @($gameSources | ForEach-Object { "src/$_" })
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    if ($Target -eq 'Windows') {
        $lib = Join-Path $raylib 'libraylib.a'
        if (!(Test-Path -LiteralPath $lib)) {
            & mingw32-make -C $raylib PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC -j 4
            if ($LASTEXITCODE -ne 0) { throw 'Desktop Raylib build failed.' }
        }
        $exe = Join-Path $out 'HissAndRun.exe'
        & gcc @warnings -O2 -I $raylib @gameSources $lib -lopengl32 -lgdi32 -lwinmm -limm32 -ldwmapi -static-libgcc -mwindows -o $exe
        if ($LASTEXITCODE -ne 0) { throw 'Windows game build failed.' }
        # Keep assets beside the executable, where the desktop asset loader looks for them.
        Copy-Item -LiteralPath assets -Destination $out -Recurse -Force
        $packageFiles = @($exe, (Join-Path $out 'assets'))
        $package = Join-Path $root 'dist/HissAndRun-Windows.zip'
    } else {
        if (!(Get-Command emcc -ErrorAction SilentlyContinue)) {
            $activate = Join-Path $tools 'emsdk/emsdk_env.ps1'
            if (!(Test-Path -LiteralPath $activate)) { throw 'Activate Emscripten SDK 4.0.20 first.' }
            $env:EMSDK_QUIET = '1'
            . $activate
            # The SDK environment script changes the current directory on some releases.
            Set-Location -LiteralPath $root
        }
        $raylibNames = @('rcore', 'rshapes', 'rtextures', 'rtext', 'utils', 'rmodels', 'raudio')
        $raylibSources = @($raylibNames | ForEach-Object { Join-Path $raylib "$_.c" })
        $entry = Join-Path $out 'index.html'
        $includes = Join-Path $raylib 'external/glfw/include'
        $webDefines = @('-DPLATFORM_WEB', '-DGRAPHICS_API_OPENGL_ES2', '-D_DEFAULT_SOURCE')
        # Raylib 5.5's Web Audio callback reads its PCM buffer through Module.HEAPF32.
        $webOptions = @('-sUSE_GLFW=3', '-sALLOW_MEMORY_GROWTH=1', '-sEXPORTED_RUNTIME_METHODS=HEAPF32')

        # Compile game files separately so the strict warning policy applies only to our C code.
        $objects = @()
        foreach ($source in $gameSources) {
            $object = Join-Path $scratch ([IO.Path]::GetFileNameWithoutExtension($source) + '-web.o')
            & emcc @warnings @webDefines -O2 -I $raylib -c $source -o $object
            if ($LASTEXITCODE -ne 0) { throw "Web compile failed for $source." }
            $objects += $object
        }
        # Preload the same assets into the browser's virtual filesystem and insert the custom shell.
        & emcc -O2 @webDefines @webOptions -I $raylib -I $includes @raylibSources @objects `
            --preload-file 'assets@/assets' --shell-file web/shell.html -o $entry
        if ($LASTEXITCODE -ne 0) { throw 'HTML5 game link failed.' }
        $packageFiles = @('index.html', 'index.wasm', 'index.js', 'index.data' |
            ForEach-Object { Join-Path $out $_ })
        $package = Join-Path $root 'dist/HissAndRun-HTML5.zip'
    }
    # Include Raylib's license in either archive along with the platform's runtime files.
    $license = Join-Path $out 'raylib-LICENSE.txt'
    Copy-Item -LiteralPath (Join-Path $raylibRoot 'LICENSE') -Destination $license -Force
    $packageFiles += $license
    # [Self-authored] The release step packages the output for upload after compiling and copying its resources.
    Compress-Archive -LiteralPath $packageFiles -DestinationPath $package -Force
    Write-Host "Created $package"
} finally {
    Pop-Location
}
