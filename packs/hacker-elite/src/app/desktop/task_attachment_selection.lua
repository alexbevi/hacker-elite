-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(count)
  for index = 1, count do
    if host.task_kind(index) ~= "" then
      host.attach_task(index)
    end
  end
  return nil
end

return {select = select}
