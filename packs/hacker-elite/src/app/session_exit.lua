-- SPDX-License-Identifier: GPL-3.0-or-later

local function plan(has_desktop)
  if has_desktop then
    return "capture-draft-and-save"
  end
  return "save"
end

return { handle = plan }
