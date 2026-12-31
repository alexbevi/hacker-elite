-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose()
  host.follow("running", 3, 0)
  return "pointer-follow"
end

local function empty()
  return ""
end

return {open = empty, compose = compose, handle = empty}
