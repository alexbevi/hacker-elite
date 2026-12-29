-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(removed, reading, reader_pending)
  if reader_pending then return "keep-reader" end
  return "list"
end

return {handle = handle}
