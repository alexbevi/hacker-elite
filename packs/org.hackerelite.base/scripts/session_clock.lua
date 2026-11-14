local delay = {1000, 150, 150, 150}
local seconds = {1, 303, 3903, 86583}
return {
  advance = function(speed, elapsed, date, head)
    if speed == 0 or elapsed <= delay[speed] then return nil end
    local delta = seconds[speed]
    if speed > 1 and head > 0 and head < math.min(4294967295, date + delta) then
      if head < date then host.step(1, false, true)
      else host.step(head - date + 2, true, true) end
    else host.step(delta, false, false) end
    return nil
  end
}
