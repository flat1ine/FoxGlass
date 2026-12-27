local defaultCameraDistanceAdjustment = 0.22
local cameraSettingDefaults = {
  foxGlassCameraDistance = defaultCameraDistanceAdjustment,
  foxGlassCameraHorizontal = 0,
  foxGlassCameraVertical = 0,
  foxGlassCameraDepth = 0,
  foxGlassFov = 110,
  foxGlassFocusDistance = 0.55,
  foxGlassAperture = 32,
}

local queueLuaLogNative
local function logFoxGlass(message, announce)
  if queueLuaLogNative == nil and InfCore and InfCore.gamePath and package and package.loadlib then
    local dllPath = InfCore.UnfungePath(InfCore.gamePath .. "/plugins/FoxGlass.dll")
    queueLuaLogNative = package.loadlib(dllPath, "FoxGlass_QueueLuaLog") or false
  end
  local queued = queueLuaLogNative and queueLuaLogNative(message .. "\n")
  if not queued and InfCore and InfCore.gamePath and io and io.open then
    local path = InfCore.UnfungePath(InfCore.gamePath .. "/plugins/FoxGlass-Lua.log")
    local file = io.open(path, "a")
    if file then
      file:write(message, "\n")
      file:close()
    elseif not announce then
      InfCore.Log(message)
    end
  end
  if announce and InfCore then InfCore.Log(message, true, true) end
end

local function getCameraSetting(name)
  local option = Ivars and Ivars[name]
  return option and option:Get() or cameraSettingDefaults[name]
end

local function getCameraFocalLength()
  if not true then return 12 end
  return 18 / math.tan(math.rad(getCameraSetting("foxGlassFov")) / 2)
end

local function newCameraOffsetSetting(name)
  return {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = cameraSettingDefaults[name],
    range = {min = -1, max = 1, increment = 0.01},
    isFloat = true,
  }
end
local leanActions = {"LEFT", "RIGHT", "UP", "DOWN", "CALL", "LIGHT_SWITCH", "PLACE_MARKER"}
local leanSettingNames = {"Package default", "Disabled", "Left", "Right", "Up", "Down",
  "Call", "Light switch", "Place marker"}
local firstKeySetting = #leanSettingNames
local leanKeyCodes = {}
for code = 48, 90 do
  if code <= 57 or code >= 65 then
    leanKeyCodes[#leanKeyCodes + 1] = code
    leanSettingNames[#leanSettingNames + 1] = "Keyboard " .. string.char(code)
  end
end
for code = 8, 254 do
  if not (code >= 48 and code <= 57) and not (code >= 65 and code <= 90) then
    leanKeyCodes[#leanKeyCodes + 1] = code
    leanSettingNames[#leanSettingNames + 1] = string.format("Keyboard VK %02X", code)
  end
end
local controllerBindings = {
  {256, "D-pad up"}, {257, "D-pad down"}, {258, "D-pad left"}, {259, "D-pad right"},
  {260, "Start"}, {261, "Back"}, {262, "Left stick click"}, {263, "Right stick click"},
  {264, "Left bumper"}, {265, "Right bumper"}, {268, "A"}, {269, "B"},
  {270, "X"}, {271, "Y"}, {272, "Left trigger"}, {273, "Right trigger"},
}
for _, binding in ipairs(controllerBindings) do
  leanKeyCodes[#leanKeyCodes + 1] = binding[1]
  leanSettingNames[#leanSettingNames + 1] = "Controller " .. binding[2]
end

local mouseBindings = {
  {1, "Left button"}, {2, "Right button"}, {4, "Middle button"},
  {5, "Side button 1 (X1)"}, {6, "Side button 2 (X2)"},
  {274, "wheel up"}, {275, "wheel down"}, {276, "wheel left"}, {277, "wheel right"},
}
for _, binding in ipairs(mouseBindings) do
  leanKeyCodes[#leanKeyCodes + 1] = binding[1]
  leanSettingNames[#leanSettingNames + 1] = "Mouse " .. binding[2]
end

local function getLeanSetting(ivarName)
  local ivar = Ivars and Ivars[ivarName]
  return ivar and ivar:Get() or 0
end

local function getLeanKeyCodes()
  return leanKeyCodes[getLeanSetting("foxGlassLeanLeft") - firstKeySetting + 1] or 0,
    leanKeyCodes[getLeanSetting("foxGlassLeanRight") - firstKeySetting + 1] or 0
end

local leanNative
local function getLeanNative()
  if leanNative ~= nil then return leanNative end
  if not (InfCore and InfCore.gamePath and package and package.loadlib) then return end
  local path = InfCore.UnfungePath(InfCore.gamePath .. "/plugins/FoxGlass.dll")
  local begin = package.loadlib(path, "FoxGlass_BeginLeanCapture")
  local poll = package.loadlib(path, "FoxGlass_PollLeanCapture")
  local read = package.loadlib(path, "FoxGlass_ReadLeanInputs")
  leanNative = begin and poll and read and {begin = begin, poll = poll, read = read} or false
  return leanNative
end

local function readLeanKeys()
  local left, right = getLeanKeyCodes()
  if left == 0 and right == 0 then return end
  local native = getLeanNative()
  if not native then return end
  local mask = native.read(left, right) or 0
  return bit.band(mask, 1) ~= 0, bit.band(mask, 2) ~= 0
end

local function getLeanButton(ivarName, defaultAction)
  local setting = getLeanSetting(ivarName)
  if setting == 1 then return nil end
  local action = setting == 0 and defaultAction or leanActions[setting - 1]
  return action and PlayerPad[action]
end

local function newLeanSetting()
  return {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = 0,
    range = {min = 0, max = #leanSettingNames - 1},
    settingNames = leanSettingNames,
  }
end

local weaponLoweringStatuses
local function canKeepWeaponRaised(available)
  if not (available and Ivars and Ivars.foxGlassKeepHolding and
    Ivars.foxGlassKeepHolding:Is(1) and PlayerStatusEx) then return false end
  local status = PlayerStatusEx
  if not PlayerInfo.AndCheckStatus{status.NORMAL_ACTION} then return false end
  if not weaponLoweringStatuses then
    weaponLoweringStatuses = {
      status.DASH, status.GUN_RELOAD, status.GUN_CYCLE, status.GUN_FIRE, status.PARALLEL_MOVE,
      status.ON_HORSE, status.HORSE_MOUNT, status.ON_VEHICLE, status.ON_HELICOPTER, status.ON_WALKERGEAR,
      status.CARRY, status.CARRY_HORSE_ACTION, status.CQC_LOCK_ON, status.CQC_MANUAL, status.CQC_HOLD,
      status.CQC_CONTINUOUS, status.BEHIND, status.BEHIND_CAMERA_SHIFT, status.LADDER, status.CLIMB_CRACK,
      status.PIPE, status.ELUDE, status.CLAMBER, status.JUMP, status.EVADE, status.FULTON, status.FULTONED,
      status.CURE, status.DAMAGE, status.UNCONSCIOUS, status.SPECIAL_ACTION, status.BUTTON_PRESS,
      status.DOOR_PICKING, status.MB_TERMINAL, status.CBOX, status.STEALTH_MODE, status.SHOWER, status.TOILET,
    }
  end
  local buttons = PlayerVars.scannedButtonsDirect or 0
  if bit.band(buttons, bit.bor(PlayerPad.HOLD or 0, PlayerPad.DASH or 0, PlayerPad.EVADE or 0,
    PlayerPad.RELOAD or 0)) ~= 0 then return false end
  return not PlayerInfo.OrCheckStatus(weaponLoweringStatuses)
end
local foxGlassCamera = (function()
local e = {}
local offset_x = 0
local offset_y = 0.8
local offset_z = 0

-- Config



local use_custom_cam = true
local recent_cover = 0
local native_view = false
local cover_camera_state = "inactive"
local cover_aim_latched = false
local was_hiding_horse = false
local flight_camera_context
local flight_camera_mission
local acc_idroid_open = false
local acc_rotation_attempts = 0
-- Pitch and yaw sampled from the preferred seated ACC view.
local acc_default_rotation = {rotX = 1.04151, rotY = 1.70318, interpTime = 0}
local read_head_position
local climb_kind
local toggle_was_held = false
local prone_camera_state
local pose_x, pose_y, pose_z, pose_distance
local phase = 0
local lean = 0
local lean_amount = 0.1771
local character_offsets = {
    [0] = {0.05, 0},
    [1] = {0, -0.02},
    [2] = {0, -0.02},
    [3] = {0, -0.02},
    [5] = {0, 0.03},
    [6] = {0, -0.05},
}
local function hasCameraStatus(name)
    local status = PlayerStatus[name] or (PlayerStatusEx and PlayerStatusEx[name])
    return status ~= nil and PlayerInfo.AndCheckStatus{status}
end

local function getHeadPosition()
    if read_head_position == nil and InfCore and InfCore.gamePath and package and package.loadlib then
        local path = InfCore.UnfungePath(InfCore.gamePath .. "/plugins/FoxGlass.dll")
        read_head_position = package.loadlib(path, "FoxGlass_ReadHeadCameraPosition") or false
    end
    if read_head_position then return read_head_position() end
end

function e.ResetFlightCamera()
    flight_camera_context, flight_camera_mission = nil, nil
    acc_idroid_open, acc_rotation_attempts = false, 0
end

local function adjustPose(x, y, z, distance, dt, crawling, standing, crouching, behindCover, carrying, inTrackedView)
    phase = phase + dt
    local shift = character_offsets[vars and vars.playerType]
    if shift then
        x = x + shift[1]
        y = y + shift[2]
    end

    if not inTrackedView then
        local cqc = hasCameraStatus("CQC_HOLD")
        if cqc or carrying or behindCover then y = y + 0.25 end
        if cqc and not behindCover then
            x = x + 0.10
            y = y + 0.10
            distance = math.min(distance + 0.3, -0.2)
        end
        if crouching and cqc then y, z = y - 0.20, z + 0.30 end
        if hasCameraStatus("CBOX") then y = 0.35 end
    end

    x = x + getCameraSetting("foxGlassCameraHorizontal")
    y = y + getCameraSetting("foxGlassCameraVertical")
    z = z + getCameraSetting("foxGlassCameraDepth")
    local alpha = math.min(1, dt / (crawling and 0.25 or 0.20))
    local distanceAlpha = math.min(1, dt / 0.15)
    pose_x = pose_x and pose_x + (x - pose_x) * alpha or x
    pose_y = pose_y and pose_y + (y - pose_y) * alpha or y
    pose_z = pose_z and pose_z + (z - pose_z) * alpha or z
    pose_distance = pose_distance and pose_distance + (distance - pose_distance) * distanceAlpha or distance

    local buttons = PlayerVars.scannedButtonsDirect or 0
    local left = getLeanButton("foxGlassLeanLeft", "LEFT")
    local right = getLeanButton("foxGlassLeanRight", "RIGHT")
    local zoomHeld = bit.band(buttons, PlayerPad.ZOOM_CHANGE) == PlayerPad.ZOOM_CHANGE
    local leanTarget = 0
    if not zoomHeld and not (InfMenu and InfMenu.menuOn) then
        local keyLeft, keyRight = readLeanKeys()
        local leaningLeft = keyLeft or (left and bit.band(buttons, left) == left)
        local leaningRight = keyRight or (right and bit.band(buttons, right) == right)
        if leaningLeft and not leaningRight then leanTarget = -lean_amount end
        if leaningRight and not leaningLeft then leanTarget = lean_amount end
    end
    lean = lean + (leanTarget - lean) * math.min(1, dt / 0.10)
    local breath = (standing and 0.01) or (crouching and 0.005) or 0
    return pose_x + lean,
        pose_y - math.abs(lean) * 0.25 + math.sin(phase * 3.14) * breath,
        pose_z, pose_distance
end

local function logProneCamera(crawling, aiming, subject)
    if not crawling then
        prone_camera_state = nil
        return
    end
    local state = (aiming and "aim" or "roam") .. (subject and " native" or " custom")
    if state == prone_camera_state then return end
    prone_camera_state = state
    logFoxGlass("Prone camera: " .. state)
end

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
local custom_distance = -0.5
local on_foot_distance = -0.6

function e.ForceResetCamera(preserveParameters)
    prone_camera_state = nil
    cover_camera_state = 'inactive'
    cover_aim_latched = false
    was_hiding_horse = false
    e.ResetFlightCamera()
    pose_x, pose_y, pose_z, pose_distance = nil, nil, nil, nil
    phase, lean = 0, 0
    setFadeDistance(nil)
    recent_cover = 0
    native_view = false
    if preserveParameters then return end
	Player.ChangeCameraParameter{}
end

function e.GetDistanceForHorse()
	if (PlayerInfo.AndCheckStatus{PlayerStatus.HORSE_IDLE}) then
		return custom_distance + 0.2
	elseif (PlayerInfo.AndCheckStatus{PlayerStatus.HORSE_TROT}) then
		return custom_distance + 0.05
	elseif (PlayerInfo.AndCheckStatus{PlayerStatus.HORSE_CANTER}) then
		return custom_distance - 0.15
	elseif (PlayerInfo.AndCheckStatus{PlayerStatus.HORSE_GALLOP}) then
		return custom_distance - 0.25
	end

	return custom_distance
end

function e.OnAllocate() end
function e.OnInitialize() end
function e.Update(resuming, flightCamera)
    local inAcc = flightCamera == "acc"
    local inTrackedView = flightCamera ~= nil
    if flight_camera_context and (flight_camera_context ~= flightCamera or flight_camera_mission ~= vars.missionCode) then
        e.ResetFlightCamera()
        pose_x, pose_y, pose_z, pose_distance = nil, nil, nil, nil
    end
    local buttons = PlayerVars.scannedButtonsDirect or 0
    local zoom = bit.band(buttons, PlayerPad.ZOOM_CHANGE) == PlayerPad.ZOOM_CHANGE
    local enable = zoom and bit.band(buttons, PlayerPad.DOWN) == PlayerPad.DOWN
    local disable = zoom and bit.band(buttons, PlayerPad.PRIMARY_WEAPON) == PlayerPad.PRIMARY_WEAPON
    if not resuming and not toggle_was_held then
        if enable then
            use_custom_cam = true
        elseif disable and use_custom_cam then
            use_custom_cam = false
            Player.SetAroundCameraManualMode(false)
            e.ForceResetCamera()
        end
    end
    toggle_was_held = enable or disable
	-- Terminate early if custom cam is disabled
	if (not use_custom_cam) then
		return
	end

	local riding_horse = PlayerInfo.AndCheckStatus{PlayerStatus.ON_HORSE}
	local hiding_horse = riding_horse and (PlayerInfo.AndCheckStatus{PlayerStatus.HORSE_HIDE_L} or PlayerInfo.AndCheckStatus{PlayerStatus.HORSE_HIDE_R})
	local riding_car = PlayerInfo.AndCheckStatus{PlayerStatus.ON_VEHICLE}
	local behind_cover = PlayerInfo.AndCheckStatus{PlayerStatus.BEHIND}
    local frame_time = Time and Time.GetFrameTime and Time.GetFrameTime() or (1 / 60)
    recent_cover = behind_cover and 2 or math.max(0, recent_cover - math.min(frame_time, 1 / 20))
	local standing = PlayerInfo.AndCheckStatus{PlayerStatus.STAND}
	local crawling = PlayerInfo.AndCheckStatus{PlayerStatus.CRAWL}
	local crouching = PlayerInfo.AndCheckStatus{PlayerStatus.SQUAT}
	local binocle = PlayerInfo.AndCheckStatus{PlayerStatus.BINOCLE}

    -- The following looks out for a "Precise aiming" event, another set of offets will be applied to compensate for the camera's zero position
    -- As always, the solution to a problem is often a simple call, here "PlayerStatus.SUBJECT" kept me away from suppressing an offset between regular aiming and precise aiming
	local aiming = PlayerInfo.AndCheckStatus{PlayerStatus.PARALLEL_MOVE}
    local native_subject = flightCamera ~= "toilet" and (binocle or PlayerInfo.AndCheckStatus{PlayerStatus.SUBJECT})
    local aim_held = bit.band(PlayerVars.scannedButtonsDirect, PlayerPad.HOLD) == PlayerPad.HOLD
    local carrying = hasCameraStatus("CARRY")
    local can_use_cover = not (riding_horse or riding_car or carrying or inTrackedView)
    local cover_shift = hasCameraStatus("BEHIND_CAMERA_SHIFT")
    local cover_context = can_use_cover and (behind_cover or cover_shift)
    if cover_context then recent_cover = 2 end
    cover_aim_latched = can_use_cover and (aiming or aim_held) and
        (cover_context or cover_aim_latched or recent_cover > 0)
    local use_cover_camera = cover_context or cover_aim_latched or
        (can_use_cover and recent_cover > 0 and not standing)
    local riding = riding_horse or riding_car or inTrackedView
    climb_kind = (hasCameraStatus("LADDER") and "ladder") or
        (hasCameraStatus("PIPE") and "pipe") or (hasCameraStatus("CLIMB_CRACK") and "rock") or nil
    local climbing = climb_kind ~= nil
    local cqc_action = hasCameraStatus("CQC_LOCK_ON") or hasCameraStatus("CQC_MANUAL") or
        hasCameraStatus("CQC_HOLD") or hasCameraStatus("CQC_CONTINUOUS")
    local upright_camera = not (native_subject or riding or use_cover_camera or crawling or climbing) and
        (standing or crouching or carrying) and not (cqc_action or hasCameraStatus("CBOX"))
    cover_camera_state = string.format("cover=%s behind=%d shift=%d hold=%d moveAim=%d carry=%d upright=%d",
        native_subject and "native" or (cover_aim_latched and "aim" or (use_cover_camera and "roam" or "none")),
        behind_cover and 1 or 0, cover_shift and 1 or 0, aim_held and 1 or 0, aiming and 1 or 0,
        carrying and 1 or 0, upright_camera and 1 or 0)
    logProneCamera(crawling, aiming or aim_held, native_subject)
    if native_subject then
        e.ResetFlightCamera()
        pose_x, pose_y, pose_z, pose_distance = nil, nil, nil, nil
        setFadeDistance(0)
        if not native_view then
            Player.SetAroundCameraManualMode(false)
            native_view = true
        end
        return
    end
    native_view = false
    local head_x, head_y, head_z, rotation_ready, pitch, yaw
    if inAcc then
        head_x, head_y, head_z, rotation_ready, pitch, yaw = getHeadPosition()
        if not head_x then
            if flight_camera_context then
                Player.SetAroundCameraManualMode(false)
                e.ForceResetCamera()
            end
            return
        end
    end
    if inTrackedView and not flight_camera_context then
        pose_x, pose_y, pose_z, pose_distance = nil, nil, nil, nil
    end

	--- Terminate early if the player is not in a situation where the custom camera should be used
	if not (riding or climbing or standing or crouching or crawling or carrying or use_cover_camera or cqc_action or hasCameraStatus('CBOX')) then
        setFadeDistance(nil)
		return
	end

	--- Use third person with custom fov for these situations


	-- Here we can check the character's stance and adjust the viewpoint
    -- accordingly by adding another offset applied only when the corresponding
    -- PlayerStatus flags are active.
	local cover_aim_held = use_cover_camera and bit.band(PlayerVars.scannedButtonsDirect, PlayerPad.HOLD) == PlayerPad.HOLD
    local shoulder_aim = aiming or cover_aim_held or ((crawling or riding_horse) and aim_held)
    local current_offset_x = offset_x
	local current_offset_y = offset_y
	local current_offset_z = offset_z

    if hiding_horse and not was_hiding_horse then e.ForceResetCamera() end
    was_hiding_horse = hiding_horse
    if riding_horse then
		current_offset_x = offset_x
		current_offset_y = hiding_horse and -0.2 or 0.32
        current_offset_z = offset_z + (hiding_horse and 0 or 0.20)
	else
		if standing then
			current_offset_x = offset_x
			current_offset_y = offset_y
			current_offset_z = offset_z
		elseif crouching then
			current_offset_x = offset_x
			current_offset_y = offset_y - 0.3
			current_offset_z = offset_z
		elseif crawling then
            -- tppfirstperson's prone offsets before character adjustments.
            current_offset_x = -0.07
            current_offset_y = -0.04
            current_offset_z = 0.49
		end
    end

	local final_distance = crawling and 0 or on_foot_distance
    if inTrackedView then
        current_offset_x, current_offset_y, current_offset_z = 0, 0, 0
        final_distance = -0.08 - defaultCameraDistanceAdjustment
    elseif climb_kind == "ladder" then
        current_offset_y = offset_y + 0.08
        final_distance = on_foot_distance
    elseif climbing then
        current_offset_y = offset_y - 0.40
        final_distance = on_foot_distance + 0.08
    elseif use_cover_camera and (behind_cover or cover_shift or cover_aim_latched) then
        current_offset_x = current_offset_x + 0.10
        current_offset_y = current_offset_y + 0.10
        final_distance = math.min((crawling and 0 or custom_distance) + 0.3, -0.2)
    end
    current_offset_x, current_offset_y, current_offset_z, final_distance =
        adjustPose(current_offset_x, current_offset_y, current_offset_z, final_distance,
            math.min(frame_time, 1 / 20), crawling and not (climbing or inTrackedView),
            standing and not (climbing or inTrackedView), crouching and not (climbing or inTrackedView),
            use_cover_camera and not climbing, carrying, inTrackedView)
	local distance_adjustment = getCameraSetting("foxGlassCameraDistance")
    if crawling and not climbing and not inTrackedView then distance_adjustment = distance_adjustment - defaultCameraDistanceAdjustment end
    final_distance = (riding_horse and e.GetDistanceForHorse() or final_distance) + distance_adjustment

	-- This will change the vanilla camera settings. Unlike mxmstr's update_manual_cam_settings function, this fiddles with the game main camera.
	-- Thing is you must call permanently it or it will reset all settings to default at every event (such as stance changing, aiming...)
	setFadeDistance(0)
    local roaming_params = {
		offset = Vector3(current_offset_x, current_offset_y, current_offset_z),
		distance = final_distance,
		focalLength = getCameraFocalLength(),
		focusDistance = getCameraSetting('foxGlassFocusDistance'),
        aperture = getCameraSetting('foxGlassAperture'),
		targetIsPlayer = true,
		target = "TppPlayer2",
		alphaDistance = 0,
	}

	-- Use the old method of manipulating the camera if the player is on the ground.
	-- This is because the new method is super jittery and unpleasant to look at.
	-- We also need special consideration for if the player is aiming since the "around" camera isn't used.

	if inTrackedView then
        local idroid_open = inAcc and TppUiCommand.IsMbDvcTerminalOpened()
        local freeLook = flightCamera == "toilet"
        local entering = not flight_camera_context
        local closed_idroid = acc_idroid_open and not idroid_open
        if inAcc and (entering or closed_idroid) then acc_rotation_attempts = 3 end
        acc_idroid_open = idroid_open
        if inAcc then
            roaming_params.targetIsPlayer = false
            roaming_params.target = Vector3(head_x, head_y + 0.04, head_z)
            roaming_params.targetInterpTime = 0
        end
        roaming_params.interpImmediately = entering or closed_idroid
        Player.SetAroundCameraManualModeParams(roaming_params)
        if entering or closed_idroid or freeLook then Player.SetAroundCameraManualMode(true) end
        if inAcc or entering or freeLook then Player.UpdateAroundCameraManualModeParams() end
        if inAcc and acc_rotation_attempts > 0 and not idroid_open and rotation_ready == 1 then
            local pitchError = math.deg(pitch) - acc_default_rotation.rotX
            local yawError = (math.deg(yaw) - acc_default_rotation.rotY + 180) % 360 - 180
            if math.abs(pitchError) < 0.1 and math.abs(yawError) < 0.1 then
                acc_rotation_attempts = 0
            else
                Player.RequestToSetCameraRotation(acc_default_rotation)
                acc_rotation_attempts = acc_rotation_attempts - 1
            end
        end
        flight_camera_context, flight_camera_mission = flightCamera, vars.missionCode
        return true
    elseif riding or climbing then
        Player.SetAroundCameraManualMode(false)
        Player.SetAroundCameraManualModeParams(roaming_params)
        Player.ChangeCameraParameter(roaming_params)
    else
        -- Prone aim also reads these parameters through the native camera hook.
        Player.SetAroundCameraManualModeParams(roaming_params)
        Player.SetAroundCameraManualMode(true)
        if use_cover_camera and not crawling and shoulder_aim then
            -- The cover shoulder camera consumes the direct parameters.
            Player.ChangeCameraParameter(roaming_params)
        else
            Player.UpdateAroundCameraManualModeParams()
            -- The DLL supplies the upright and prone pose at the native camera calculation.
            if not upright_camera and not crawling and shoulder_aim then
                Player.ChangeCameraParameter(roaming_params)
            end
        end
    end

end
function e.OnTerminate() end

function e.IsCustomCameraEnabled() return use_custom_cam end
function e.IsNativeView() return native_view end
function e.GetClimbKind() return climb_kind end
function e.GetLean() return lean end
function e.HasHelicopterStatus() return hasCameraStatus('ON_HELICOPTER') or hasCameraStatus('EXIT_HELICOPTER') end
function e.GetProneCameraStatus() return (prone_camera_state or 'inactive') .. ' anchor=dll' end
function e.GetCoverCameraStatus() return cover_camera_state end
return e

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

local lastCharacterState
local lastCharacterWrite = 0
local reportedStateFileError = false
local pendingCapture
local attachedVisibilityNative
local publishCameraStateNative

local function updateAttachedVisibility(hideFace, opaqueArm, hideGoggles, hideChest)
  if attachedVisibilityNative == nil and (hideFace or opaqueArm or hideGoggles or hideChest) and
    InfCore and InfCore.gamePath and package and package.loadlib then
    local path = InfCore.UnfungePath(InfCore.gamePath .. "/plugins/FoxGlass.dll")
    attachedVisibilityNative = package.loadlib(path, "FoxGlass_UpdateAttachedVisibility") or false
  end
  if attachedVisibilityNative then
    attachedVisibilityNative(hideFace and 1 or 0, opaqueArm and 1 or 0, hideGoggles and 1 or 0, hideChest and 1 or 0)
  end
end

local cinematicBlockedMissions = {
  [1] = true, [5] = true, [40010] = true, [40020] = true, [40050] = true, [40060] = true,
}

local function beginLeanCapture(ivarName)
  local native = getLeanNative()
  if not native or not native.begin() then
    logFoxGlass("FoxGlass could not start native lean capture.", true)
    return
  end
  pendingCapture = {ivar = ivarName, expires = os.time() + 8}
  logFoxGlass("Release your inputs, then press a key or button, or scroll the mouse wheel.", true)
end

local function finishLeanCapture()
  if not pendingCapture then return end
  if os.time() >= pendingCapture.expires then
    pendingCapture = nil
    logFoxGlass("Lean input capture expired.", true)
    return
  end
  local code = leanNative.poll()
  if not code then return end
  local ivar = Ivars[pendingCapture.ivar]
  pendingCapture = nil
  for i, binding in ipairs(leanKeyCodes) do
    if binding == code then
      ivar:Set(firstKeySetting + i - 1)
      logFoxGlass("Lean input saved.", true)
      return
    end
  end
end

local function publishCharacterState(active, prone, horse, cinematicAllowed, visibilityAllowed, climbing, cameraPhase, inAcc,
  weaponRaised)
  if not (InfCore and InfCore.gamePath) then return end
  local state = "off"
  local nativeView = cameraPhase == "native" or cameraPhase == "binoculars"
  if (active or nativeView) and vars.playerType and vars.playerPartsType and vars.playerCamoType and vars.playerHandType then
    state = string.format("%d %d %d %d %d %s", vars.missionCode, vars.playerType,
      vars.playerPartsType, vars.playerCamoType, vars.playerHandType,
      nativeView and "N" or (horse and "H" or (prone and "P" or "!")))
    local mouse = Ivars and Ivars.foxGlassMouseSensitivity
    if active and mouse then state = state .. string.format(" mouse=%d", mouse:Get()) end
  end
  local disableGameplayCamera = (active and (cameraPhase == "acc" or cameraPhase == "pequod" or cameraPhase == "toilet")) or
    (cinematicAllowed and Ivars and Ivars.foxGlassDisableCinematicCamera and Ivars.foxGlassDisableCinematicCamera:Is(1))
  state = state .. " cine=" .. (disableGameplayCamera and "1" or "0")
  local hideSlungPrimary = visibilityAllowed and Ivars and Ivars.foxGlassHideSlungPrimary and
    Ivars.foxGlassHideSlungPrimary:Is(1)
  state = state .. " sling=" .. (hideSlungPrimary and "1" or "0")
  local keepHolding = active and Ivars and Ivars.foxGlassKeepHolding and Ivars.foxGlassKeepHolding:Is(1)
  state = state .. " wsp=" .. (keepHolding and "1" or "0")
  if keepHolding and weaponRaised then state = state .. " raised=1" end
  state = state .. " climb=" .. ((climbing == "ladder" or climbing == "rock") and "1" or "0")
  if climbing then state = state .. " climbType=" .. climbing end
  local coverSticking = Ivars and Ivars.foxGlassCoverSticking
  state = state .. " coverSticking=" .. (coverSticking and coverSticking:Is(1) and "1" or "0")
  local coverTrace = visibilityAllowed and Ivars and Ivars.foxGlassTraceCover
  state = state .. " traceCover=" .. (coverTrace and coverTrace:Is(1) and "1" or "0")
  if inAcc then state = state .. " acc=1" end
  state = state .. " camera=" .. (cameraPhase or (active and "custom" or "stock"))
  if prone then state = state .. " " .. foxGlassCamera.GetProneCameraStatus() end
  if active then
    local lens = math.floor(getCameraFocalLength() * 1000 + 0.5)
    local headDistance = getCameraSetting("foxGlassCameraDistance") - defaultCameraDistanceAdjustment
    state = state .. string.format(" lens=%d headDistance=%d ", lens, math.floor(headDistance * 1000 + 0.5))
      .. foxGlassCamera.GetCoverCameraStatus()
    if not cameraPhase then
      local lean = foxGlassCamera.GetLean()
      state = state .. string.format(" headOffset=%d,%d,%d",
        math.floor((getCameraSetting("foxGlassCameraHorizontal") + lean) * 1000 + 0.5),
        math.floor((getCameraSetting("foxGlassCameraVertical") - math.abs(lean) * 0.25) * 1000 + 0.5),
        math.floor(getCameraSetting("foxGlassCameraDepth") * 1000 + 0.5))
    end
  end
  if publishCameraStateNative == nil and package and package.loadlib then
    local path = InfCore.UnfungePath(InfCore.gamePath .. "/plugins/FoxGlass.dll")
    publishCameraStateNative = package.loadlib(path, "FoxGlass_PublishCameraState") or false
  end
  if publishCameraStateNative and publishCameraStateNative(state) then return end
  if not (io and io.open) then return end
  local now = os.clock()
  if state == lastCharacterState and (state == "off cine=0" or
    (now >= lastCharacterWrite and now - lastCharacterWrite < 0.25)) then return end
  local path = InfCore.UnfungePath(InfCore.gamePath .. "/FoxGlass-CharacterState.txt")
  local file, openError = io.open(path, "w")
  if not file then
    if not reportedStateFileError then
      logFoxGlass("FoxGlass could not publish camera state: " .. tostring(openError))
      reportedStateFileError = true
    end
    return
  end
  file:write(state)
  file:close()
  lastCharacterState = state
  lastCharacterWrite = now
end

local coverTraceState, coverTraceInput
local coverTraceStatuses = {
  "BEHIND", "BEHIND_CAMERA_SHIFT", "BEHIND_SIDE_CQC_ENABLED", "BEHIND_FORCE_CROUCH",
}
local function traceCoverTransition(playable, custom)
  local trace = Ivars and Ivars.foxGlassTraceCover
  if not (playable and trace and trace:Is(1) and PlayerVars and PlayerInfo and InfCore) then
    coverTraceState, coverTraceInput = nil, nil
    return
  end
  local active = {}
  for _, name in ipairs(coverTraceStatuses) do
    local status = PlayerStatus[name] or (PlayerStatusEx and PlayerStatusEx[name])
    if status and PlayerInfo.AndCheckStatus{status} then active[#active + 1] = name end
  end
  local state = #active > 0 and table.concat(active, "+") or "clear"
  local stance = PlayerInfo.AndCheckStatus{PlayerStatus.CRAWL} and "prone"
    or (PlayerInfo.AndCheckStatus{PlayerStatus.SQUAT} and "crouch" or "stand")
  local input = string.format("%s %s raw=(%.2f,%.2f) game=(%.2f,%.2f) buttons=%08x/%08x",
    custom and "custom" or "stock", stance,
    PlayerVars.leftStickXDirect or 0, PlayerVars.leftStickYDirect or 0,
    PlayerVars.leftStickX or 0, PlayerVars.leftStickY or 0,
    PlayerVars.scannedButtonsDirect or 0, PlayerVars.scannedButtons or 0)
  if coverTraceState and coverTraceState ~= state then
    logFoxGlass(string.format("FoxGlass cover %s -> %s mission=%s prior=[%s] now=[%s]",
      coverTraceState, state, tostring(vars and vars.missionCode), coverTraceInput, input))
  end
  coverTraceState, coverTraceInput = state, input
end

local function suspendCamera(phase, preserveParameters)
  updateAttachedVisibility(false, false)
  traceCoverTransition(false, false)
  publishCharacterState(false, false, false, false, false, false, phase)
  updateFoxGlassCamera(true, nil, preserveParameters)
end

local playerMessageTable
local pequodCameraUntil = 0
local vehicleTransitionUntil = 0
local vehicleTransitionSawCutIn = false
local vehicleHeadActive = false
local toiletCarryPrompt
local toiletCarryUntil = 0
local carryPlacementCutIn = false

local function resetActionCamera()
  vehicleTransitionUntil, vehicleTransitionSawCutIn, vehicleHeadActive = 0, false, false
  toiletCarryPrompt, toiletCarryUntil, carryPlacementCutIn = nil, 0, false
end

local function rememberPequodTransition(playerId)
  if not (playerId and Tpp.IsPlayer(playerId) and vars) or TppMission.IsFOBMission(vars.missionCode) then return end
  -- Passenger loading can start before the helicopter occupancy flag is set.
  pequodCameraUntil = os.clock() + 3
end

local function rememberVehicleTransition(playerIndex, rideFlag, vehicleId)
  if playerIndex ~= PlayerInfo.GetLocalPlayerIndex() then return end
  if (rideFlag == 0 or rideFlag == 1) and vehicleId and vehicleId ~= GameObject.NULL_ID then
    vehicleTransitionUntil = os.clock() + 4
    vehicleTransitionSawCutIn = false
  end
end

local function useVehicleHeadCamera(cutIn)
  local vehicleId = vars and vars.playerVehicleGameObjectId
  local inVehicle = PlayerInfo.AndCheckStatus{PlayerStatus.ON_VEHICLE} or
    (vehicleId and Tpp.IsVehicle(vehicleId))
  if vehicleTransitionUntil > 0 then
    if cutIn then
      vehicleTransitionSawCutIn = true
    elseif vehicleTransitionSawCutIn or os.clock() >= vehicleTransitionUntil then
      vehicleTransitionUntil = 0
    end
  end
  vehicleHeadActive = inVehicle or vehicleTransitionUntil > 0 or (vehicleHeadActive and cutIn)
  return vehicleHeadActive
end

local function rememberToiletCarryPrompt(playerIndex)
  if playerIndex == PlayerInfo.GetLocalPlayerIndex() and vars and vars.playerPosX and vars.playerPosZ and
    PlayerInfo.AndCheckStatus{PlayerStatus.CARRY} then
    toiletCarryPrompt = {vars.playerPosX, vars.playerPosZ}
  end
end

local function isLoadingPortableToilet(cutIn)
  if not vars then return false end
  local status = PlayerStatusEx
  local carrying = PlayerInfo.AndCheckStatus{PlayerStatus.CARRY}
  if not cutIn then
    carryPlacementCutIn = false
  elseif carrying and not (status.CARRY_HORSE_ACTION and PlayerInfo.AndCheckStatus{status.CARRY_HORSE_ACTION}) then
    -- The placement cut-in can start with only CARRY set alongside CUTIN.
    carryPlacementCutIn = true
    toiletCarryPrompt, toiletCarryUntil = nil, 0
  end
  if carryPlacementCutIn then return true end
  if not (toiletCarryPrompt or toiletCarryUntil > 0) then return false end
  local toilet = PlayerStatus.TOILET or (status and status.TOILET)
  local door = status and status.TOILET_DOOR
  local special = status and status.SPECIAL_ACTION
  local placing = (toilet and PlayerInfo.AndCheckStatus{toilet}) or
    (door and PlayerInfo.AndCheckStatus{door}) or
    (special and PlayerInfo.AndCheckStatus{special})
  local now = os.clock()
  if toiletCarryPrompt then
    local dx = vars.playerPosX - toiletCarryPrompt[1]
    local dz = vars.playerPosZ - toiletCarryPrompt[2]
    local actionMask = PlayerPad.ACTION or (InfButton and InfButton.ACTION) or 32
    local action = PlayerVars and (bit.band(PlayerVars.scannedButtonsDirect or 0, actionMask) ~= 0 or
      bit.band(PlayerVars.scannedButtons or 0, actionMask) ~= 0)
    if dx * dx + dz * dz > 1 then
      toiletCarryPrompt = nil
    elseif placing or (carrying and action) then
      -- The action can take over the camera before the CARRY status drops.
      toiletCarryUntil = now + 2
      toiletCarryPrompt = nil
    elseif not carrying then
      toiletCarryPrompt = nil
    end
  end
  if toiletCarryUntil > 0 and (now < toiletCarryUntil or placing) then return true end
  toiletCarryUntil = 0
  return false
end

local function registerPlayerMessages()
  pequodCameraUntil = 0
  resetActionCamera()
  playerMessageTable = Tpp.MakeMessageExecTable(Tpp.StrCode32Table{
    Player = {
      {msg = "RideHelicopter", func = rememberPequodTransition},
      {msg = "RideHelicopterWithHuman", func = rememberPequodTransition},
      {msg = "OnVehicleRide_Start", func = rememberVehicleTransition},
      {msg = "IconToiletOnShown", func = rememberToiletCarryPrompt},
    },
  })
end

local module = {
  registerIvars = {"foxGlassLeanLeft", "foxGlassLeanRight",
    "foxGlassCameraDistance", "foxGlassCameraHorizontal", "foxGlassCameraVertical", "foxGlassCameraDepth",
    "foxGlassFocusDistance", "foxGlassAperture",
    "foxGlassMouseSensitivity", "foxGlassDisableCinematicCamera", "foxGlassHideSlungPrimary",
    "foxGlassCoverSticking", "foxGlassTraceCover", "foxGlassKeepHolding", "foxGlassHideChest"},
  registerMenus = {"foxGlassMenu"},
  foxGlassLeanLeft = newLeanSetting(),
  foxGlassLeanRight = newLeanSetting(),
  foxGlassCameraDistance = newCameraOffsetSetting("foxGlassCameraDistance"),
  foxGlassCameraHorizontal = newCameraOffsetSetting("foxGlassCameraHorizontal"),
  foxGlassCameraVertical = newCameraOffsetSetting("foxGlassCameraVertical"),
  foxGlassCameraDepth = newCameraOffsetSetting("foxGlassCameraDepth"),
  foxGlassFocusDistance = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = cameraSettingDefaults.foxGlassFocusDistance,
    range = {min = 0.01, max = 1000, increment = 0.05},
    isFloat = true,
  },
  foxGlassAperture = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = cameraSettingDefaults.foxGlassAperture,
    range = {min = 0.001, max = 1000, increment = 0.1},
    isFloat = true,
  },
  FoxGlassCaptureLeft = function() beginLeanCapture("foxGlassLeanLeft") end,
  FoxGlassCaptureRight = function() beginLeanCapture("foxGlassLeanRight") end,
  foxGlassMouseSensitivity = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = 1000,
    range = {min = 100, max = 2000, increment = 10},
  },
  foxGlassDisableCinematicCamera = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = 1,
    range = {min = 0, max = 1},
    settingNames = {"Off", "On"},
  },
  foxGlassHideSlungPrimary = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = 1,
    range = {min = 0, max = 1},
    settingNames = {"Off", "On"},
  },
  foxGlassHideChest = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = 1,
    range = {min = 0, max = 1},
    settingNames = {"Off", "On"},
  },
  foxGlassCoverSticking = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = 0,
    range = {min = 0, max = 1},
    settingNames = {"Off", "On"},
  },
  foxGlassTraceCover = {
    default = 0,
    range = {min = 0, max = 1},
    settingNames = {"Off", "On"},
  },
  foxGlassKeepHolding = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = 0,
    range = {min = 0, max = 1},
    settingNames = {"Off", "On"},
  },
  FoxGlassEnableOriginalFeatures = function()
    Ivars.foxGlassDisableCinematicCamera:Set(1)
    Ivars.foxGlassHideSlungPrimary:Set(1)
    if InfMenu and InfMenu.DisplayCurrentMenu then InfMenu.DisplayCurrentMenu() end
  end,
  foxGlassMenu = {
    parentRefs = {"InfMenuDefs.safeSpaceMenu", "InfMenuDefs.inMissionMenu"},
    options = {"Ivars.foxGlassCameraDistance", "Ivars.foxGlassCameraHorizontal",
      "Ivars.foxGlassCameraVertical", "Ivars.foxGlassCameraDepth", "Ivars.foxGlassFocusDistance",
      "Ivars.foxGlassAperture",
      "Ivars.foxGlassLeanLeft", "Ivars.foxGlassLeanRight",
      "FoxGlass.FoxGlassCaptureLeft", "FoxGlass.FoxGlassCaptureRight", "Ivars.foxGlassMouseSensitivity",
      "Ivars.foxGlassDisableCinematicCamera", "Ivars.foxGlassHideSlungPrimary", "Ivars.foxGlassHideChest",
      "Ivars.foxGlassCoverSticking", "Ivars.foxGlassTraceCover", "Ivars.foxGlassKeepHolding",
      "FoxGlass.FoxGlassEnableOriginalFeatures"},
  },
  langStrings = {
    eng = {
      foxGlassMenu = "FoxGlass",
      foxGlassFov = "Horizontal field of view",
      foxGlassCameraDistance = "Camera distance adjustment",
      foxGlassCameraHorizontal = "Camera horizontal offset (X)",
      foxGlassCameraVertical = "Camera vertical offset (Y)",
      foxGlassCameraDepth = "Camera depth offset (Z)",
      foxGlassFocusDistance = "Depth of field focus distance",
      foxGlassAperture = "Depth of field aperture",
      foxGlassLeanLeft = "Lean left action",
      foxGlassLeanRight = "Lean right action",
      foxGlassCaptureLeft = "Press or scroll to bind lean left",
      foxGlassCaptureRight = "Press or scroll to bind lean right",
      foxGlassMouseSensitivity = "Custom camera mouse sensitivity",
      foxGlassDisableCinematicCamera = "Disable gameplay camera cut-ins",
      foxGlassHideSlungPrimary = "Hide slung primary weapon",
      foxGlassHideChest = "Hide chest mesh",
      foxGlassCoverSticking = "Cover sticking",
      foxGlassTraceCover = "Log cover transitions",
      foxGlassEnableOriginalFeatures = "Enable original features",
      foxGlassKeepHolding = "Keep weapon raised",
    },
    help = {
      eng = {
        foxGlassHideChest = "Hide the equipped outfit's chest wherever FoxGlass hides the head. First-person ACC always hides a supported chest. Requires a separate chest mesh so the arms stay visible.",
        foxGlassHideSlungPrimary = "Hide the slung primary in roaming views. Shoulder aim and native first-person aim show the slung weapon.",
        foxGlassKeepHolding = "Keep the weapon at shoulder height during ordinary on-foot movement. Sprinting, climbing, and other actions use their normal poses.",
        foxGlassCoverSticking = "Allow automatic wall-cover entry when you move into a wall in the FoxGlass camera.",
        foxGlassFov = "Horizontal FOV in degrees for FoxGlass views, including head-anchored views. Infinite Heaven controls its own lens settings in stock camera modes.",
        foxGlassCameraDistance = "Higher values move the camera backward. In a head-anchored view, 0.22 keeps the default framing.",
      },
    },
  },
  updateOutsideGame = true,
  Init = function()
    registerPlayerMessages()
    publishCharacterState(false, false, false, false, false, false)
  end,
  OnReload = registerPlayerMessages,
  OnMissionCanStart = function()
    foxGlassCamera.ResetFlightCamera()
    resetActionCamera()
  end,
  OnMessage = function(sender, messageId, arg0, arg1, arg2, arg3, strLogText)
    if not playerMessageTable then return end
    Tpp.DoMessage(playerMessageTable, TppMission.CheckMessageOption, sender, messageId,
      arg0, arg1, arg2, arg3, strLogText)
  end,
  Update = function(checks)
    finishLeanCapture()
    if TppGameStatus.IsSet("heli_common_sequence.lua", "S_IS_SORTIE_PREPARATION") then
      suspendCamera("prep", true)
      return
    end
    local demo = DemoDaemon and (DemoDaemon.IsDemoPlaying() or DemoDaemon.IsDemoPaused())
    local missionCode = vars and vars.missionCode
    local inAcc = missionCode and TppMission.IsHelicopterSpace(missionCode)
    -- Continue can restore the ACC mission code before the title camera and
    -- loading screen have released the player. Let the first playable frame
    -- acquire the head target and apply the saved default orientation.
    if inAcc and ((gvars and gvars.ini_isTitleMode) or
      TppGameStatus.IsSet("heli_common_sequence.lua", "S_IS_TITLE_SCREEN") or
      TppGameStatus.IsSet("heli_common_sequence.lua", "S_IS_BLACK_LOADING") or
      (Player.IsLoading and Player.IsLoading())) then
      suspendCamera("loading", true)
      return
    end
    local accSequence = inAcc and TppSequence and TppSequence.GetCurrentSequenceName and
      TppSequence.GetCurrentSequenceName()
    if accSequence == "Seq_Game_WeaponCustomize" or accSequence == "Seq_Game_WeaponCustomizeEnd" then
      suspendCamera("customize", true)
      return
    end
    local ridingPequod = missionCode and not inAcc and ((checks and checks.inSupportHeli) or
      (PlayerInfo and foxGlassCamera.HasHelicopterStatus()))
    if ridingPequod then pequodCameraUntil = 0 end
    local inPequod = ridingPequod or (missionCode and not inAcc and os.clock() < pequodCameraUntil)
    local outsideGameplay = checks and not (checks.inGame or checks.inSafeSpace or inPequod)
    if demo or outsideGameplay or (checks and checks.usingAltCamera) then
      suspendCamera(demo and "demo" or (outsideGameplay and "transition" or "ih-alt"))
      return
    end
    local actionCamera
    if not (inAcc or inPequod) then
      local cutInStatus = PlayerStatusEx and PlayerStatusEx.CUTIN
      local cutIn = cutInStatus and PlayerInfo.AndCheckStatus{cutInStatus}
      if useVehicleHeadCamera(cutIn) then
        carryPlacementCutIn = false
        local terminalStatus = PlayerStatusEx and PlayerStatusEx.MB_TERMINAL
        if TppUiCommand.IsMbDvcTerminalOpened() or
          (terminalStatus and PlayerInfo.AndCheckStatus{terminalStatus}) then
          suspendCamera("vehicle-idroid", true)
          return
        end
        actionCamera = "vehicle"
      elseif isLoadingPortableToilet(cutIn) then
        actionCamera = "toilet"
      end
    end
    if actionCamera and foxGlassCamera.IsCustomCameraEnabled() then
      if actionCamera == "toilet" then
        -- Use the around camera's input while the DLL keeps the render position at the head.
        updateFoxGlassCamera(false, actionCamera)
      else
        if cameraActive then Player.SetAroundCameraManualMode(false) end
        updateFoxGlassCamera(true, nil, true)
      end
      traceCoverTransition(false, false)
      local playerType = vars.playerType
      local hideFace = playerType and playerType >= 0 and playerType <= 6
      local verifiedModel = hideFace and playerType <= 3
      local hideChest = verifiedModel and Ivars and Ivars.foxGlassHideChest and Ivars.foxGlassHideChest:Is(1)
      updateAttachedVisibility(hideFace, verifiedModel, true, hideChest)
      publishCharacterState(true, false, false, false, true, false, actionCamera)
      return
    end
    local playable = checks and (checks.inGame or checks.inSafeSpace)
    local flightCamera = inAcc and "acc" or (inPequod and "pequod") or nil
    local flightCameraReady = updateFoxGlassCamera(false, flightCamera)
    local nativeView = cameraActive and foxGlassCamera.IsNativeView()
    local binoculars = nativeView and PlayerInfo.AndCheckStatus{PlayerStatus.BINOCLE}
    local custom = cameraActive and foxGlassCamera.IsCustomCameraEnabled() and not nativeView and
      (not flightCamera or flightCameraReady)
    local onFootControls = playable and custom and not (inAcc or inPequod) and not checks.inMenu and not pendingCapture and
      not (InfMenu and (InfMenu.menuOn or InfMenu.quickMenuOn)) and not TppUiCommand.IsMbDvcTerminalOpened()
    local climbing = custom and foxGlassCamera.GetClimbKind()
    local mounted = custom and PlayerInfo.AndCheckStatus{PlayerStatus.ON_HORSE}
    local weaponRaised = canKeepWeaponRaised(onFootControls and not climbing)
    traceCoverTransition(playable, custom)
    local inPlayableState = checks and (checks.inGame or checks.inSafeSpace)
    local cinematicAllowed = inPlayableState and not cinematicBlockedMissions[missionCode]
    local firstPerson = custom or nativeView
    local playerType = vars and vars.playerType
    local verifiedModel = playerType and playerType >= 0 and playerType <= 3
    local hideFace = firstPerson and playerType and playerType >= 0 and playerType <= 6
    local hideChest = firstPerson and verifiedModel and
      (inAcc or (Ivars and Ivars.foxGlassHideChest and Ivars.foxGlassHideChest:Is(1)))
    updateAttachedVisibility(hideFace, (custom or (nativeView and not binoculars)) and verifiedModel, firstPerson, hideChest)
    local prone = custom and not (mounted or climbing or inAcc or inPequod) and PlayerInfo.AndCheckStatus{PlayerStatus.CRAWL}
    local phase = nativeView and (binoculars and "binoculars" or "native") or
      (not cameraActive and "waiting") or (custom and (inAcc and "acc" or (inPequod and "pequod"))) or nil
    publishCharacterState(custom, prone, mounted, cinematicAllowed, inPlayableState, climbing, phase, inAcc, weaponRaised)
  end,
  OnTerminate = function()
    pequodCameraUntil = 0
    resetActionCamera()
    updateAttachedVisibility(false, false)
    publishCharacterState(false, false, false, false, false, false)
    if cameraActive then
      Player.SetAroundCameraManualMode(false)
      foxGlassCamera.ForceResetCamera()
      cameraActive = false
    end
  end,
}
if true then
  module.foxGlassFov = {
    save = IvarProc.CATEGORY_EXTERNAL,
    default = cameraSettingDefaults.foxGlassFov,
    range = {min = 1, max = 179, increment = 1},
    isFloat = true,
  }
  module.registerIvars[#module.registerIvars + 1] = "foxGlassFov"
  table.insert(module.foxGlassMenu.options, 1, "Ivars.foxGlassFov")
end
return module
