-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  if host.caught_allowed() then
    host.apply_prefix()
    host.apply_connection()
    host.apply_response()
    host.select_caught_legal("world.caught-legal")
  end
  return nil
end

return { run = run }
