-- SPDX-License-Identifier: GPL-3.0-or-later
local proxy, firewall = 1, 2

local function delete(directory)
  if host.system_running(proxy) then return "proxy" end
  if directory == "usr" then
    return host.system_running(firewall) and "firewall" or "ready"
  end
  if directory == "log" then return "ready" end
  if directory == "sys" then
    return host.file_count() == 0 and "ready-format" or "ready"
  end
  return "inaccessible"
end

local function erase_logs()
  for slot = 0, host.log_count() - 1 do
    if host.log_present(slot) then
      host.replace_log(slot, "Unknown", " ", -1, 0)
    end
  end
end

local function erase(directory)
  if directory == "usr" then host.format_files()
  elseif directory == "log" then erase_logs()
  else error("Unsupported console erase directory") end
  return true
end

local function shutdown(system_files_deleted)
  if host.system_running(proxy) then return "proxy" end
  if not system_files_deleted then return "reboot" end
  if host.stoppable() then host.stop() end
  return "kernel-missing"
end

return { delete = delete, erase = erase, shutdown = shutdown }
