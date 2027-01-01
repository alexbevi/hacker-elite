-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("wrap_cells", "hacker-elite:password-panel-legacy-rows", "")
  return nil
end

local function wrap_cells()
  host.expect_text_cell("label_cell", 255, 393, 110)
  host.expect_text_cell("glyph_cell", 255, 393, 25)
  host.expect_text_cell("glyph_cell", 280, 393, 25)
  host.expect_text_cell("glyph_cell", 255, 423, 25)
  assert(host.layout_text_cells(3, 255, 393, 110, 2, 25, 30, 25) == "cells")
  return nil
end

return {cases = cases, wrap_cells = wrap_cells}
