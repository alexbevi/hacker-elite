-- SPDX-License-Identifier: GPL-3.0-or-later

local function next_task(previous_index, count)
  if previous_index < count then
    return previous_index + 1
  end
  return 0
end

return {next_task = next_task}
