param(
    [string]$GamePath = 'E:\SteamLibrary\steamapps\common\MGS_TPP',
    [string]$SnakeBitePath = 'E:\Games\SnakeBite',
    [string]$StockArchive = (Join-Path $GamePath 'master\0\00.dat.original'),
    [ValidatePattern('^\d+(\.\d+){1,3}$')][string]$PackageVersion = '0.27',
    [ValidateRange(-2.0, 0.0)][double]$CameraDistance = -0.60,
    [ValidateRange(-2.0, 0.0)][double]$ShoulderAimDistance = -0.30,
    [ValidateRange(0.0, 1.0)][double]$FadeDistance = 0,
    [ValidateRange(1.0, 179.0)][double]$RoamingFov = 87,
    [ValidateRange(0.01, 1000.0)][double]$ShoulderFocusDistance = 0.55,
    [ValidateRange(0.001, 100.0)][double]$ShoulderAperture = 32,
    [ValidatePattern('^[A-Z][A-Z0-9_]*$')][string]$LeanLeft = 'LEFT',
    [ValidatePattern('^[A-Z][A-Z0-9_]*$')][string]$LeanRight = 'RIGHT',
    [switch]$OriginalLens,
    [switch]$StockHorseDither,
    [switch]$SubjectiveCameraProbe,
    [switch]$InfiniteHeaven
)

$ErrorActionPreference = 'Stop'
if ($InfiniteHeaven -and $SubjectiveCameraProbe) {
    throw 'Choose either the Infinite Heaven edition or the subjective camera probe.'
}
$gameVersion = (Get-Item -LiteralPath (Join-Path $GamePath 'mgsvtpp.exe')).VersionInfo.FileVersion
if ($gameVersion -ne '1.0.15.4') { throw "This port targets MGSV 1.0.15.4. Found $gameVersion." }
$makeBite = Get-Item -LiteralPath (Join-Path $SnakeBitePath 'makebite.exe')
$buildDir = Join-Path $PSScriptRoot 'builds'
[void][IO.Directory]::CreateDirectory($buildDir)
$utf8 = [Text.UTF8Encoding]::new($false)

Add-Type -AssemblyName System.IO.Compression.FileSystem

if ($InfiniteHeaven) {
    $modName = 'FoxGlass'
    $outputStem = 'FoxGlass'
    $description = 'Infinite Heaven module with custom camera and visibility controls.'
    $scriptPath = 'GameDir/mod/modules/FoxGlass.lua'
    $payload = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'FoxGlass.lua'))
    $culture = [Globalization.CultureInfo]::InvariantCulture
    $settings = @{
        CameraDistance = 'local on_foot_distance'
        RoamingFov = 'foxGlassFov'
        ShoulderFocusDistance = 'foxGlassFocusDistance'
        ShoulderAperture = 'foxGlassAperture'
    }
    foreach ($option in $settings.GetEnumerator()) {
        if ($PSBoundParameters.ContainsKey($option.Key)) {
            $setting = [regex]::Escape($option.Value)
            $value = $PSBoundParameters[$option.Key].ToString($culture)
            $payload = [regex]::Replace($payload, "(?m)^([ \t]*$setting = )-?\d+(?:\.\d+)?(?=,?\r?$)", ('${1}' + $value))
        }
    }
    if ($PSBoundParameters.ContainsKey('FadeDistance')) {
        $fade = $FadeDistance.ToString($culture)
        $payload = [regex]::Replace($payload, '(?m)^([ \t]*setFadeDistance\()0(\)\r?\n[ \t]*local roaming_params =)', ('${1}' + $fade + '${2}'))
        $payload = $payload.Replace('alphaDistance = 0,', "alphaDistance = $fade,")
    }
    if ($PSBoundParameters.ContainsKey('LeanLeft')) {
        $payload = $payload.Replace('getLeanButton("foxGlassLeanLeft", "LEFT")', ('getLeanButton("foxGlassLeanLeft", "{0}")' -f $LeanLeft))
    }
    if ($PSBoundParameters.ContainsKey('LeanRight')) {
        $payload = $payload.Replace('getLeanButton("foxGlassLeanRight", "RIGHT")', ('getLeanButton("foxGlassLeanRight", "{0}")' -f $LeanRight))
    }
    if ($StockHorseDither) {
        $payload = $payload.Replace('horse and "H"', 'horse and "M"')
    }
    if ($OriginalLens) {
        $description = 'Infinite Heaven camera module with a fixed 12 mm lens for custom views and stock native aiming.'
        $payload = $payload.Replace('if not true then return 12 end', 'if not false then return 12 end')
        $payload = $payload.Replace('if true then', 'if false then')
        $payload = $payload.Replace('focalLength = getCameraFocalLength(),', 'focalLength = 12,')
    }
} else {
    $originalMod = [IO.Compression.ZipFile]::OpenRead((Join-Path (Split-Path -Parent $PSScriptRoot) 'Camera-Source.zip'))
    try {
        $reader = [IO.StreamReader]::new($originalMod.GetEntry('Assets/tpp/script/lib/CustomCamera.lua').Open())
        try { $camera = $reader.ReadToEnd() } finally { $reader.Dispose() }
    } finally { $originalMod.Dispose() }

    # Tune the on-foot distance independently of the original D-Horse and prone cameras.
    $camera = $camera.Replace("`r`n", "`n")
    $distance = $CameraDistance.ToString([Globalization.CultureInfo]::InvariantCulture)
    $aimDistance = $ShoulderAimDistance.ToString([Globalization.CultureInfo]::InvariantCulture)
    $fade = $FadeDistance.ToString([Globalization.CultureInfo]::InvariantCulture)
    # MGSV's horizontal focal length uses a 36 mm frame.
    $roamingFocalLength = (18 / [Math]::Tan($RoamingFov * [Math]::PI / 360)).ToString('0.######', [Globalization.CultureInfo]::InvariantCulture)
    $aimFocus = $ShoulderFocusDistance.ToString([Globalization.CultureInfo]::InvariantCulture)
    $aimAperture = $ShoulderAperture.ToString([Globalization.CultureInfo]::InvariantCulture)
    $roamingLens = $roamingFocalLength
    if ($OriginalLens) { $roamingLens = '12' }
    $cameraReplacements = [ordered]@{
        'local custom_distance = -0.5' = "local custom_distance = -0.5`nlocal on_foot_distance = $distance`nlocal shoulder_aim_distance = $aimDistance"
        'local final_distance = crawling and 0 or custom_distance' = 'local final_distance = crawling and 0 or on_foot_distance'
        'alphaDistance = 14,' = ''
        'local use_custom_cam = true' = @"
local use_custom_cam = true
local recent_cover = 0
local native_view = false
local active_fade_distance = nil

local function setFadeDistance(distance)
    if distance == active_fade_distance then return end
    if distance ~= nil then
        Player.SetAroundCameraMaxDistanceForAlphaExamination(distance)
    else
        Player.UnsetAroundCameraMaxDistanceForAlphaExamination()
    end
    active_fade_distance = distance
end
"@
        'local behind_cover = PlayerInfo.AndCheckStatus{PlayerStatus.BEHIND}' = @'
local behind_cover = PlayerInfo.AndCheckStatus{PlayerStatus.BEHIND}
    local frame_time = Time and Time.GetFrameTime and Time.GetFrameTime() or (1 / 60)
    recent_cover = behind_cover and 2 or math.max(0, recent_cover - math.min(frame_time, 1 / 20))
'@
        "local full_aiming = (aiming or horse_aiming) and PlayerInfo.AndCheckStatus{PlayerStatus.SUBJECT}" = @'
if binocle or PlayerInfo.AndCheckStatus{PlayerStatus.SUBJECT} then
        setFadeDistance(nil)
        if not native_view then
            Player.SetAroundCameraManualMode(false)
            Player.ChangeCameraParameter{}
            native_view = true
        end
        return
    end
    native_view = false
    local use_cover_camera = not riding_horse and (behind_cover or (recent_cover > 0 and not (standing and not aiming)))
'@
        'if (not riding_horse and not (standing or crouching or crawling)) then' = @'
if not (riding_horse or standing or crouching or crawling or use_cover_camera) then
        setFadeDistance(nil)
'@
        'function e.ForceResetCamera()' = "function e.ForceResetCamera()`n    setFadeDistance(nil)`n    recent_cover = 0`n    native_view = false"
        'riding_car or (behind_cover and not full_aiming) or binocle' = 'riding_car'
        'local current_offset_x = offset_x' = @"
local cover_aim_held = use_cover_camera and bit.band(PlayerVars.scannedButtonsDirect, PlayerPad.HOLD) == PlayerPad.HOLD
    local shoulder_aim = aiming or cover_aim_held
    setFadeDistance(not riding_horse and (shoulder_aim and 0 or $fade) or nil)
    local current_offset_x = offset_x
"@
        "Player.ChangeCameraParameter{`n`t`t`tfocalLength = focal_length_third_person`n`t`t}" = "setFadeDistance(nil)`n`t`tPlayer.ChangeCameraParameter{}"
        'local focal_length = 12' = ''
        'local focal_length_third_person = 12' = ''
        'focalLength = focal_length,' = "focalLength = not shoulder_aim and $roamingLens or nil,"
        'focusDistance = 8.75,' = "focusDistance = shoulder_aim and $aimFocus or 8.75,`n        aperture = shoulder_aim and $aimAperture or nil,"
        'local focal_length_full_aiming = 20' = ''
        "if (riding_horse or aiming) then`n`t`tPlayer.SetAroundCameraManualMode(false)" = @'
local camera_params = roaming_params
    if use_cover_camera then
        -- Match tppfirstperson's cover offsets and drive the active camera each frame.
        if not aiming then current_offset_y = current_offset_y + 0.25 end
        if behind_cover then
            current_offset_x = current_offset_x + 0.10
            current_offset_y = current_offset_y + 0.10
        end
        roaming_params.offset = Vector3(current_offset_x, current_offset_y, current_offset_z)
        roaming_params.distance = behind_cover and math.min((crawling and 0 or custom_distance) + 0.3, -0.2) or final_distance
        if shoulder_aim then roaming_params.alphaDistance = 0 end
        Player.SetAroundCameraManualMode(false)
        Player.ChangeCameraParameter(roaming_params)
    elseif riding_horse then
        Player.SetAroundCameraManualMode(false)
        Player.ChangeCameraParameter(camera_params)
    elseif aiming then
        -- Keep the roaming camera primed while the weapon camera is active.
        Player.SetAroundCameraManualModeParams(roaming_params)
        Player.SetAroundCameraManualMode(true)
        Player.UpdateAroundCameraManualModeParams()
        camera_params = {
                cameraType = PlayerCamera and PlayerCamera.Tps,
                offset = roaming_params.offset,
                distance = crawling and roaming_params.distance or shoulder_aim_distance,
                alphaDistance = 0,
                focusDistance = roaming_params.focusDistance,
                aperture = roaming_params.aperture,
                targetIsPlayer = true,
                target = roaming_params.target,
        }
'@
    }
    if ($OriginalLens) {
        $cameraReplacements['focalLength = focal_length,'] = 'focalLength = 12,'
        if (!$InfiniteHeaven) {
            $nativeMarker = 'local full_aiming = (aiming or horse_aiming) and PlayerInfo.AndCheckStatus{PlayerStatus.SUBJECT}'
            $cameraReplacements[$nativeMarker] = [regex]::Replace($cameraReplacements[$nativeMarker], '(?m)^        return', "        Player.ChangeCameraParameter{focalLength = binocle and 12 or 20}`n        return")
            $aimMarker = "if (riding_horse or aiming) then`n`t`tPlayer.SetAroundCameraManualMode(false)"
            $cameraReplacements[$aimMarker] = $cameraReplacements[$aimMarker].Replace('focusDistance = roaming_params.focusDistance,', "focalLength = roaming_params.focalLength,`n                focusDistance = roaming_params.focusDistance,")
        }
    }
    $aimTable = 'local camera_params = full_aiming and\s*\{[^{}]*\} or \{'
    if ([regex]::Matches($camera, $aimTable).Count -ne 1) { throw 'Expected one original aim parameter table.' }
    $camera = [regex]::Replace($camera, $aimTable, 'local roaming_params = {')
    $camera = [regex]::Replace($camera, '(?m)^[ \t]*local horse_aiming = [^\n]*\n', '')
    foreach ($replacement in $cameraReplacements.GetEnumerator()) {
        if ([regex]::Matches($camera, [regex]::Escape($replacement.Key)).Count -ne 1) {
            throw "Expected one camera source marker: $($replacement.Key)"
        }
        $camera = $camera.Replace($replacement.Key, $replacement.Value)
    }

    $modName = 'FoxGlass Standalone Preview'
    $outputStem = 'FoxGlass-Standalone'
    $description = "FoxGlass camera with $RoamingFov degree horizontal roaming FOV and stock aim zoom. Replaces TppMain.lua."
    if ($SubjectiveCameraProbe) {
        $camera = $camera.Replace("`r`n", "`n")
        $anchorText = "            native_view = true`n        end`n        return"
        if ([regex]::Matches($camera, [regex]::Escape($anchorText)).Count -ne 1) {
            throw 'Expected one native camera handoff.'
        }
        $camera = $camera.Replace($anchorText, @'
            native_view = true
        end
        if not binocle and PlayerCamera and PlayerCamera.Subjective then
            Player.ChangeCameraParameter{
                cameraType = PlayerCamera.Subjective,
                offset = Vector3(0.15, 0.05, 0),
                focalLength = 28,
            }
        end
        return
'@)
        $camera = $camera.Replace("    native_view = false`n    local use_cover_camera", "    if native_view then Player.ChangeCameraParameter{} end`n    native_view = false`n    local use_cover_camera")
        $modName = 'FoxGlass Subjective Camera Probe'
        $outputStem = 'FoxGlass-SubjectiveCameraProbe'
        $description = 'Tests positioning and focal length while native first-person aim retains control of model visibility. Replaces TppMain.lua.'
    }
    # Keep the original camera module scoped privately inside the stock script.
    $cameraIntegration = @"
local foxGlassCamera = (function()
$camera
end)()

local cameraActive = false
local function updateFoxGlassCamera(suspend, flightCamera, preserveParameters)
  if not mvars or not vars or not gvars or gvars.ini_isTitleMode
    or (not flightCamera and mvars.mis_missionStateIsNotInGame ~= false)
    or TppMission.IsFOBMission(vars.missionCode)
    or TppMission.IsGameOver()
    or suspend == true
    or DemoDaemon.IsDemoPlaying()
    or not PlayerVars then
    if cameraActive then
      if not preserveParameters then Player.SetAroundCameraManualMode(false) end
      foxGlassCamera.ForceResetCamera(preserveParameters)
      cameraActive = false
    end
    return
  end
  local resuming = not cameraActive
  cameraActive = true
  return foxGlassCamera.Update(resuming, flightCamera)
end

"@
        [void][Reflection.Assembly]::LoadFrom((Join-Path $SnakeBitePath 'GzsTool.Core.dll'))
        [GzsTool.Core.Utility.Hashing]::ReadDictionary((Join-Path $SnakeBitePath 'qar_dictionary.txt'))
        $archive = [IO.File]::OpenRead($StockArchive)
        try {
            $qar = [GzsTool.Core.Qar.QarFile]::new()
            $qar.Read($archive)
            $entry = $qar.Entries | Where-Object FilePath -EQ '/Assets/tpp/script/lib/TppMain.lua'
            $reader = [IO.StreamReader]::new($entry.Export($archive).DataStream.Invoke())
            try { $main = $reader.ReadToEnd() } finally { $reader.Dispose() }
        } finally { $archive.Dispose() }

        $anchor = 'function e.SetUpdateFunction(e)'
        $updateListEnd = 'TppMission.UpdateForMissionLoad}p=#a'
        foreach ($marker in $anchor, $updateListEnd) {
            if ([regex]::Matches($main, [regex]::Escape($marker)).Count -ne 1) {
                throw "Expected one stock TppMain marker: $marker"
            }
        }
        $scriptPath = 'Assets/tpp/script/lib/TppMain.lua'
        $payload = $main.Replace($anchor, "$cameraIntegration$anchor")
        $payload = $payload.Replace($updateListEnd, 'TppMission.UpdateForMissionLoad,updateFoxGlassCamera}p=#a')
    }

$stage = Join-Path ([IO.Path]::GetTempPath()) ('mgsv-camera-' + [guid]::NewGuid().ToString('N'))
$inputDirectory = Join-Path $stage 'input'
$scriptFile = Join-Path $inputDirectory $scriptPath
[void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($scriptFile))
[IO.File]::WriteAllText($scriptFile, $payload, $utf8)
$expectedEntries = 2
if ($InfiniteHeaven) {
    $pluginName = 'FoxGlass.dll'
    $pluginFile = Join-Path $buildDir $pluginName
    if (!(Test-Path -LiteralPath $pluginFile -PathType Leaf)) {
        throw "Missing $pluginFile. Run Build-WeaponVisibility.ps1 before packaging the Infinite Heaven edition."
    }
    $pluginTarget = "/plugins/$pluginName"
    $pluginPath = "GameDir$pluginTarget"
    $stagedPlugin = Join-Path $inputDirectory $pluginPath
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($stagedPlugin))
    [IO.File]::Copy($pluginFile, $stagedPlugin)
    $expectedEntries++
}
$metadata = @"
<?xml version="1.0" encoding="utf-8"?>
<ModEntry Name="$modName" Version="$PackageVersion" Author="arhivach, MXMSTR and contributors">
  <MGSVersion Version="$gameVersion" />
  <SBVersion Version="$($makeBite.VersionInfo.FileVersion)" />
  <Description>$description</Description>
</ModEntry>
"@
[IO.File]::WriteAllText((Join-Path $inputDirectory 'metadata.xml'), $metadata, $utf8)
$tools = Join-Path $stage 'tool'
[void][IO.Directory]::CreateDirectory($tools)
Get-ChildItem -LiteralPath $SnakeBitePath -File |
    Where-Object { $_.Name -match '^(makebite\.exe(\.config)?|.*\.dll|.*dictionary\.txt)$' } |
    Copy-Item -Destination $tools
$process = Start-Process -FilePath (Join-Path $tools 'makebite.exe') -ArgumentList ('"' + $inputDirectory + '"') -WorkingDirectory $tools -WindowStyle Hidden -PassThru
if (!$process.WaitForExit(15000)) {
    Stop-Process -Id $process.Id -ErrorAction SilentlyContinue
    throw "MakeBite timed out. Staged files: $stage"
}
$package = Join-Path $inputDirectory 'mod.mgsv'
if ($process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $package)) {
    throw "MakeBite failed (exit $($process.ExitCode)). Staged files: $stage"
}
$zip = [IO.Compression.ZipFile]::OpenRead($package)
try {
    $luaEntries = @($zip.Entries | Where-Object FullName -Match '\.lua$')
    if ($zip.Entries.Count -ne $expectedEntries -or $luaEntries.Count -ne 1 -or $luaEntries[0].FullName -cne $scriptPath) {
        throw 'Unexpected Lua payload in package.'
    }
    $reader = [IO.StreamReader]::new($luaEntries[0].Open())
    try {
        if ($reader.ReadToEnd() -cne $payload) { throw 'Packaged script differs from generated script.' }
    } finally { $reader.Dispose() }
    if ($InfiniteHeaven) {
        foreach ($marker in 'GetProneCameraStatus', 'traceCoverTransition', 'foxGlassEnableOriginalFeatures') {
            if (!$payload.Contains($marker)) { throw "Generated module is missing $marker." }
        }
        if ($payload.Contains('prone_head_anchor_attempted')) {
            throw 'Prone head anchor must retry when the player object is not ready.'
        }
    }
    $reader = [IO.StreamReader]::new($zip.GetEntry('metadata.xml').Open())
    try { [xml]$builtMetadata = $reader.ReadToEnd() } finally { $reader.Dispose() }
    if ($InfiniteHeaven) {
        $fileEntries = $builtMetadata.SelectNodes('//FileEntry')
        $filePaths = @($fileEntries | ForEach-Object { $_.FilePath })
        $moduleTarget = $scriptPath.Substring('GameDir'.Length)
        if ($filePaths.Count -ne 2 -or $filePaths -cnotcontains $moduleTarget -or
            $filePaths -cnotcontains $pluginTarget -or $builtMetadata.SelectNodes('//QarEntry|//FpkEntry').Count) {
            throw 'Expected GameDir entries for the Infinite Heaven module and its plugin.'
        }
        $pluginEntry = $zip.GetEntry($pluginPath)
        if (!$pluginEntry) { throw "Package is missing $pluginPath." }
        $pluginStream = $pluginEntry.Open()
        try {
            if ((Get-FileHash -InputStream $pluginStream).Hash -ne (Get-FileHash -LiteralPath $stagedPlugin).Hash) {
                throw 'Packaged DLL differs from the staged build.'
            }
        } finally { $pluginStream.Dispose() }
    } elseif (!($builtMetadata.ModEntry.QarEntries.QarEntry | Where-Object FilePath -Match '/TppMain\.lua$')) {
        throw 'Package metadata is missing the QAR entry for TppMain.lua.'
    }
} finally { $zip.Dispose() }

$output = Join-Path $buildDir "$outputStem-v$PackageVersion.mgsv"
[IO.File]::Copy($package, $output, $true)
Get-Item -LiteralPath $output
