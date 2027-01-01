-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(phase, word_list, targeted)
  if word_list and targeted then return "dictionary" end
  if phase == "target" then return "retain" end
  if phase == "reload-visible" then return "reflow" end
  if phase == "reload-waiting" or not targeted then return "waiting" end
  return "guess"
end

return {select = select}
