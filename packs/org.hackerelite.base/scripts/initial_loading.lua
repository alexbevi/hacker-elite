-- Initial connection; page navigation is separate from world/session creation.
local phase = 0
local number = "234.773.0.666"
local index = 1

local function dial()
  if index > #number then
    host.show_diagonal("start_link", 354, 244, 104)
    host.reveal_status("org.hackerelite.base:onboarding.loading.acknowledging", 800)
    host.play_sound("sounds/ringout.wav", 0.25)
    host.wait(900)
    host.hide_dialler()
    phase = 5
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
return {
  start = function()
    host.cache_sound("sounds/newmail.wav")
    host.cache_sound("sounds/ringout.wav")
    host.cache_sound("sounds/phonepickup.wav")
    for digit = 1, 9 do host.cache_sound("sounds/" .. digit .. ".wav") end
    host.wait(2000)
    return nil
  end,
  advance = function()
    if phase == 4 then dial(); return nil end
    phase = phase + 1
    if phase == 1 then
      host.reveal_status("org.hackerelite.base:onboarding.loading.connecting", 1500)
      host.wait(1500)
    elseif phase == 2 then
      host.show_image("start_localhost", "local-computer", 230, 200, 64, 78)
      host.show_image("start_key", "key", 330, 220, 32, 32)
      host.show_link("start_keylink", 287, 235, 42)
      host.wait(800)
    elseif phase == 3 then
      host.show_image("start_target", "public-server", 690, 320, 100, 100)
      host.show_image("start_lock", "lock", 650, 340, 32, 32)
      host.show_link("start_locklink", 682, 355, 31)
      host.move("start_target", 490, 320, 500)
      host.move("start_lock", 450, 340, 500)
      host.move("start_locklink", 482, 355, 500)
      host.play_sound("sounds/newmail.wav", 0.25)
      host.wait(800)
    elseif phase == 4 then
      host.show_dialler(400, 170)
      local now = host.uptime()
      if now > 109 then dial() else host.wait(109 - now) end
    elseif phase == 6 then
      host.play_sound("sounds/phonepickup.wav", 0.25)
      host.request_public_server()
    end
    return nil
  end
}
