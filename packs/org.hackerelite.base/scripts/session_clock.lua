local delay = {1000, 150, 150, 150}
local seconds = {1, 303, 3903, 86583}
return {
  advance = function(speed, elapsed)
    if speed == 0 or elapsed <= delay[speed] then return 0 end
    return seconds[speed]
  end
}
