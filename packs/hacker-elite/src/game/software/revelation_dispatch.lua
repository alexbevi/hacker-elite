-- SPDX-License-Identifier: GPL-3.0-or-later

local function dispatch(pending, terminal)
  if not terminal then
    for _ = 1, pending do
      if not host.start_next() then break end
    end
  end
  return nil
end

return {dispatch = dispatch}
