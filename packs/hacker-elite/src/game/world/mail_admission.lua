-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(recipient)
  if recipient == "PLAYER" then return "deliver" end
  if recipient == "" then return "bounce" end
  return "queue"
end

return { select = select }
