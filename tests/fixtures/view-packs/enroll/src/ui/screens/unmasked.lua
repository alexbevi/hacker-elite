-- SPDX-License-Identifier: GPL-3.0-or-later
return {
  open = function() return "unmasked" end,
  handle = function() return "" end,
  compose = function()
    host.region("visible", 100, 110, 200, 25, "edit", "")
    host.editor("password", "visible", "text")
    return "form"
  end,
}
