-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("responses", "hacker-elite:tasks.file-target", "")
  return nil
end

local function responses()
  for _, remote in ipairs({false, true}) do
    for _, occupied in ipairs({false, true}) do
      for _, task in ipairs({"file-copier", "file-deleter", "decrypter", "voice-analyser"}) do
        assert(host.choose(task, remote, occupied) == "deliver", task)
      end
      for _, task in ipairs({
        "tutorial", "password-breaker", "trace-tracker", "decypher", "log-deleter", "security-disabler",
      }) do
        assert(host.choose(task, remote, occupied) == "complete", task)
      end
      assert(host.choose("log-undeleter", remote, occupied) == "reject")
      assert(host.choose("unsupported", remote, occupied) == "reject")
    end
  end
  return nil
end

return {cases = cases, responses = responses}
