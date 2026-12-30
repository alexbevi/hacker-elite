-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle()
  host.notice("quicksave", "hacker-elite:quicksave.failed-title", "hacker-elite:quicksave.failed")
  return nil
end

return { handle = handle }
