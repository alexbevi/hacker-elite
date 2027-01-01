-- SPDX-License-Identifier: GPL-3.0-or-later

return {
  open = function() return "reply" end,
  compose = (...).document.reply,
  handle = function(state) return state end,
}
