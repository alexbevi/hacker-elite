-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("width_and_caption", "hacker-elite:security-disable-progress", "")
  return nil
end

local function width_and_caption()
  local function expect(before, after, required, completed, width, caption)
    host.expect_integer("set_width", width)
    assert(host.step_extended_progress(before, after, before, required, completed) == caption)
  end

  expect("analyze", "analyze", 3, 1, 13, "")
  expect("analyze", "disable", 3, 3, 40, "")
  expect("disable", "success", 3, 4, 146, "success")
  expect("disable", "failed", 3, 2, 93, "failed")
  expect("disable", "success", 0, 0, -2147483648, "success")
  expect("disable", "disable", 1, 2147483647, -2147483648, "")
  return nil
end

return {cases = cases, width_and_caption = width_and_caption}
