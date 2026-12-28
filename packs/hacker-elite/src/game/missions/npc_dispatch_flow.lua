-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  host.prepare_investigator()
  if host.choose_mission() then
    host.queue_attempt()
  end
  return nil
end

return { run = run }
