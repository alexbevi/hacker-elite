-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(notifications, finance, status)
  if notifications then host.prepare_notifications() end
  if finance then host.prepare_finance() end
  if status then host.prepare_status() end
  return "prepared"
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
