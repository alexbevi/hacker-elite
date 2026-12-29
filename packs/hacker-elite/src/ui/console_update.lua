-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(now, revealing, deadline, head_delay)
  if revealing then return "reveal" end
  if deadline >= 0 then
    local elapsed = (now - deadline) & 0xffffffff
    if elapsed == 0 or elapsed >= 0x80000000 then return "wait" end
  end
  if head_delay < 0 then return "wait" end
  if head_delay > 0 then return "delay" end
  return "dispatch"
end

local function empty()
  return ""
end

return { open = empty, handle = handle, compose = empty }
