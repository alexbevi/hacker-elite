-- Script34 runs before page 6 creates its status control, so entry stays blank.
local phase = 0
local number = "127.0.0.1"
local index = 1
local function dial()
  if index > #number then
    local x = host.bounds("start_key", "x")
    local y = host.bounds("start_key", "y")
    local w = host.bounds("start_key", "width")
    local h = host.bounds("start_key", "height")
    local size = host.bounds("start_lock", "x") - x - 16
    host.show_diagonal("start_link", x + 8 + w // 2, y + 8 + h // 2, size)
    host.reveal_status("org.hackerelite.base:gateway.connection.acknowledging", 700)
    host.wait(3500)
    host.hide_dialler()
    phase = 6
    return
  end
  local digit
  repeat
    digit = string.byte(number, index)
    index = index + 1
  until (digit >= 49 and digit <= 57) or index > #number
  if digit >= 49 and digit <= 57 then
    host.set_dialler(string.sub(number, 1, index - 1), digit - 48)
    host.play_sound("sounds/" .. string.char(digit) .. ".wav", 0.25)
  end
  host.wait(109)
end
local function depart()
  local x = host.bounds("start_lock", "x")
  local y = host.bounds("start_lock", "y")
  local w = host.bounds("start_lock", "width")
  local h = host.bounds("start_lock", "height")
  host.move("start_target", 690, 320, 500)
  host.move("start_lock", 650, 340, 500)
  host.move("start_locklink", x + 200 + w, y - 1 + h // 2, 500)
  host.play_sound("sounds/newmailreverse.wav", 0.25)
  host.reveal_status("org.hackerelite.base:gateway.connection.establishing", 600)
  host.wait(1000)
  phase = 3
end
return {
  start = function()
    host.cache_sound("sounds/newmailreverse.wav")
    host.cache_sound("sounds/newmail.wav")
    for digit = 1, 9 do host.cache_sound("sounds/" .. digit .. ".wav") end
    host.cache_image("gateway-computer")
    host.cache_dialler()
    host.show_image("start_target", "public-server", 490, 320, 100, 100)
    host.show_image("start_localhost", "local-computer", 230, 200, 64, 78)
    host.show_image("start_key", "key", 330, 220, 32, 32)
    host.show_link("start_keylink", 287, 235, 42)
    host.show_image("start_lock", "lock", 450, 340, 32, 32)
    host.show_link("start_locklink", 482, 355, 31)
    host.show_diagonal("start_link", 354, 244, 104)
    host.wait(800)
    phase = 1
    return nil
  end,
  advance = function()
    if phase == 1 then
      host.remove("start_link")
      host.wait(600)
      phase = 2
    elseif phase == 2 then
      depart()
    elseif phase == 3 then
      local x = host.bounds("start_target", "x")
      if x < 640 then
        depart()
      elseif x > 640 then
        local w = host.bounds("start_lock", "width")
        local h = host.bounds("start_lock", "height")
        host.remove("start_target")
        host.show_image("start_target2", "gateway-computer", 706, 320, 64, 80)
        host.send_to_back("start_target2")
        host.move("start_target2", 506, 320, 500)
        host.move("start_lock", 450, 340, 500)
        host.move("start_locklink", 450 + w, 339 + h // 2, 500)
        host.play_sound("sounds/newmail.wav", 0.25)
        host.wait(1000)
        phase = 4
      end
    elseif phase == 4 then
      host.show_dialler(400, 170)
      phase = 5
      local now = host.uptime()
      if now > 109 then dial() else host.wait(109 - now) end
    elseif phase == 5 then
      dial()
    elseif phase == 6 then
      host.request_completion()
      phase = 7
    end
    return nil
  end
}
