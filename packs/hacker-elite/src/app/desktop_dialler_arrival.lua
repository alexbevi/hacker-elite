-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(source, available)
  if not available then
    host.notice("hacker-elite:desktop.destination.unavailable.title", "hacker-elite:desktop.destination.unavailable.body")
    return "notice"
  end
  if source == "account" then return "account" end
  return "connect"
end

return {handle = handle}
