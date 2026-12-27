-- SPDX-License-Identifier: GPL-3.0-or-later
local toolbar = { launcher = "hacker-elite:software-launcher" }
toolbar.panes = {
  { name = "hardware", destination = "hacker-elite:hardware-pane" },
  { name = "memory", destination = "hacker-elite:memory-pane" },
  { name = "status", destination = "hacker-elite:status-pane" },
  { name = "finance", destination = "hacker-elite:finance-pane" },
  { name = "send-mail", destination = "hacker-elite:mail-composer", id = "sendmail", image = "newmail" },
  { name = "connection-analysis", destination = "hacker-elite:connection-analysis", id = "analyser", upgrade = true },
}

function toolbar.find(name)
  for _, pane in ipairs(toolbar.panes) do
    if pane.name == name then return pane end
  end
end

function toolbar.is_form_id(name)
  for i = 1, #name do
    if name:sub(i, i) == ":" then return true end
  end
  return false
end

return toolbar
