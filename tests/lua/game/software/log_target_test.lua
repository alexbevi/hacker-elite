-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("responses", "hacker-elite:tasks.log-target", "")
  return nil
end

local function responses()
  for _, statement in ipairs({false, true}) do
    for _, editable in ipairs({false, true}) do
      assert(host.choose("log-deleter", statement, editable) == "deliver-and-trace")
      assert(host.choose("log-undeleter", statement, editable) == "deliver-and-trace")
      assert(host.choose("log-modifier", statement, editable) == "deliver")
      assert(host.choose("file-copier", statement, editable) == "complete")
      assert(host.choose("unsupported", statement, editable) == "complete")
    end
  end
  return nil
end

return {cases = cases, responses = responses}
