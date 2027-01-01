-- SPDX-License-Identifier: GPL-3.0-or-later

local rows = (...).password_panel_rows

local function handle(...)
  rows.place(...)
  return "cells"
end

return {handle = handle}
