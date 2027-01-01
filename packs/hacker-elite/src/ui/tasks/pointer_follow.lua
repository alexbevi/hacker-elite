-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose()
  host.follow_when("running", "selected", 3, 0, true)
  return "pointer-follow"
end

local function empty()
  return ""
end

return {open = empty, compose = compose, handle = empty}
