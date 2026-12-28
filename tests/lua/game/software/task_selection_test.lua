-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("automatic", "hacker-elite:tasks.selection", "")
  return nil
end

local function automatic()
  assert(host.choose("launch", "Tutorial", 1.0))
  assert(host.choose("complete-target", "File_Copier", 1.0))
  assert(not host.choose("retire", "File_Copier", 1.0))
  return nil
end

return {cases = cases, automatic = automatic}
