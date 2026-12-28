-- SPDX-License-Identifier: GPL-3.0-or-later

local function empty()
  return ""
end

local function compose(capability)
  local prefix = "hacker-elite:" .. capability .. ".ui."
  if capability == "log-deleter" or capability == "log-undeleter" then
    host.version_tooltip("title", prefix .. "title")
  else
    host.tooltip("title", prefix .. "title")
  end
  host.tooltip("progress", prefix .. "progress.tooltip")
  host.tooltip("close", prefix .. "close.tooltip")
  return "tooltips"
end

return {open = empty, handle = empty, compose = compose}
