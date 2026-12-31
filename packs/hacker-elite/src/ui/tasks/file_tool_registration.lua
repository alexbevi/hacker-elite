-- SPDX-License-Identifier: GPL-3.0-or-later

local layouts = {
  ["file-copier"] = "hacker-elite:file-copier-window",
  ["file-deleter"] = "hacker-elite:file-deleter-window",
  defrag = "hacker-elite:defrag-window",
  decrypter = "hacker-elite:decrypter-window",
  ["log-deleter"] = "hacker-elite:log-deleter-window",
  ["log-undeleter"] = "hacker-elite:log-undeleter-window",
  ["log-modifier"] = "hacker-elite:log-modifier-window",
}

local function layout_for(kind)
  return layouts[kind]
end

return {layout_for = layout_for}
