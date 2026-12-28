-- SPDX-License-Identifier: GPL-3.0-or-later

local function visible(phase, has_draft)
  return phase == "editing" and has_draft
end

return {visible = visible}
