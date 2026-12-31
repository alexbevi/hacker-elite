-- SPDX-License-Identifier: GPL-3.0-or-later

local function width(program, phase, finished, required, completed)
  if required == 0 then return 0 end
  local probe = program == "LAN_Probe"
  local offset = (phase == "links" or (probe and finished)) and 60 or 0
  return completed * (probe and 60 or 120) // required + offset
end

local function handle(program, before, after, displayed, required, completed, placing, discovered)
  local finished = after == "finished"
  if not (placing and (finished or after == "failed")) then
    host.set_width(width(program, displayed, finished, required, completed))
  end
  if discovered then host.play("done.wav", 100) end
  if placing then host.move_with("absolute", 300) end
  if before ~= after and after ~= "targeted" then return after end
  return ""
end

return { handle = handle }
