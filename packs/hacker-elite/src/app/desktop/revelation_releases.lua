-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(pending, terminal)
  if not terminal then
    for _ = 1, pending do
      if not host.start_next() then break end
    end
  end
  return "handled"
end

return {handle = handle}
