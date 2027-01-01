-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(count)
  for index = 1, count do
    host.update_counter(index)
  end
  return nil
end

return { run = run }
