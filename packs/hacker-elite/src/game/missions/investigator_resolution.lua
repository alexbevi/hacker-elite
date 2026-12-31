-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(has_selection)
  if has_selection then
    host.use_selected()
  else
    host.create_agent()
  end
  return nil
end

return { run = run }
