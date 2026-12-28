-- SPDX-License-Identifier: GPL-3.0-or-later
return {
  open = function() return "broken" end,
  handle = function() return "" end,
  compose = function() error("Fixture rejects form composition") end,
}
