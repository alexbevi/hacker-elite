-- SPDX-License-Identifier: GPL-3.0-or-later

return {
  open = function() return "tooltip" end,
  compose = (...).hud_notification_tooltip.compose,
  handle = function(state) return state end,
}
