-- SPDX-License-Identifier: GPL-3.0-or-later
local toolbar = {}
toolbar.panes = {
  { name = "hardware" },
  { name = "memory" },
  { name = "status" },
  { name = "finance" },
  { name = "send-mail", operation = "pane.composer", id = "sendmail", image = "newmail" },
  { name = "connection-analysis", id = "analyser", upgrade = true },
}

function toolbar.find(name)
  for _, pane in ipairs(toolbar.panes) do
    if pane.name == name then return pane end
  end
end

return toolbar
