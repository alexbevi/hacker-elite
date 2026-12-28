-- SPDX-License-Identifier: GPL-3.0-or-later

local function classify(_, observation)
  if observation == "" then return "other" end
  return observation
end

return {classify = classify}
