-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("capture_draft_only_on_desktop", "hacker-elite:session-exit", "")
  return nil
end

local function capture_draft_only_on_desktop()
  assert(host.session_exit(true) == "capture-draft-and-save")
  assert(host.session_exit(false) == "save")
  return nil
end

return { cases = cases, capture_draft_only_on_desktop = capture_draft_only_on_desktop }
