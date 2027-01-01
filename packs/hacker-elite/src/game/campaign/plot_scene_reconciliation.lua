-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(count)
  for index = 1, count do
    host.place(index, host.admits(index))
  end
  return nil
end

return {run = run}
