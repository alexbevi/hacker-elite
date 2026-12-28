-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function compose(_, _, height)
  host.caption_offset(5, 3 + height // 2)
  return "caption-placement"
end

return {open = empty, handle = empty, compose = compose}
