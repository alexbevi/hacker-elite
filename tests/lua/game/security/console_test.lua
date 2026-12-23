-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  for _, name in ipairs({ "proxy", "firewall", "system", "erase", "shutdown", "lan" }) do
    host.test(name, "hacker-elite:world.console", "")
  end
  return nil
end

local function proxy()
  host.stub_index_flag("system_running", 1, true)
  assert(host.delete("usr") == "proxy")
  assert(host.delete("sys") == "proxy")
  assert(host.shutdown(true) == "proxy")
  return nil
end

local function firewall()
  host.stub_index_flag("system_running", 1, false)
  host.stub_index_flag("system_running", 2, true)
  assert(host.delete("usr") == "firewall")
  assert(host.delete("log") == "ready")
  assert(host.delete("rec") == "inaccessible")
  return nil
end

local function system()
  host.stub_index_flag("system_running", 1, false)
  host.stub_count("file_count", 0)
  assert(host.delete("sys") == "ready-format")
  host.stub_count("file_count", 1)
  assert(host.delete("sys") == "ready")
  return nil
end

local function erase()
  host.stub_count("log_count", 3)
  host.stub_index_flag("log_present", 0, true)
  host.stub_index_flag("log_present", 1, false)
  host.stub_index_flag("log_present", 2, true)
  host.expect_log("replace_log", 0, "Unknown", " ", -1, 0)
  host.expect_log("replace_log", 2, "Unknown", " ", -1, 0)
  assert(host.erase("log"))
  return nil
end

local function shutdown()
  host.stub_index_flag("system_running", 1, false)
  host.stub_boolean("stoppable", true)
  host.expect_call("stop")
  assert(host.shutdown(true) == "kernel-missing")
  return nil
end

local function lan()
  host.stub_index_flag("system_running", 1, false)
  host.stub_boolean("stoppable", false)
  assert(host.shutdown(false) == "reboot")
  assert(host.shutdown(true) == "kernel-missing")
  return nil
end

return { cases = cases, proxy = proxy, firewall = firewall, system = system,
         erase = erase, shutdown = shutdown, lan = lan }
