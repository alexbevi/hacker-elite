-- SPDX-License-Identifier: GPL-3.0-or-later

local indefinite = -2147483648

local function progress_width(stage, required, completed)
  assert(required >= 0 and completed >= 0, "Invalid progress counters")
  if required == 0 then return indefinite end

  local ratio = host.ext_div(host.ext_integer(completed), host.ext_integer(required))
  local width = host.ext_mul(ratio, host.ext_integer(stage == "analyze" and 40 or 80))
  if stage == "disable" then
    width = host.ext_add(width, host.ext_integer(40))
  end
  if host.ext_compare(width, host.ext_number(2147483648.0)) >= 0 then
    return indefinite
  end
  return host.ext_truncate(width)
end

local function handle(before, after, stage, required, completed)
  host.set_width(progress_width(stage, required, completed))
  if before ~= after and (after == "success" or after == "failed") then
    return after
  end
  return ""
end

return { handle = handle }
