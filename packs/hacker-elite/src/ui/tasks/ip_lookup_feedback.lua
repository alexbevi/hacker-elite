-- SPDX-License-Identifier: GPL-3.0-or-later

local captions = {
  reset = "prompt",
  missing = "missing",
  located = "name",
  reported = "",
}

local function caption(outcome)
  return assert(captions[outcome])
end

return { caption = caption }
