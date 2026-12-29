-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  for _, name in ipairs({"target_and_reset", "source_loss", "work_completion", "ineligible_completion"}) do
    host.test(name, "hacker-elite:tasks.decrypter-flow", "")
  end
  return nil
end

local function target_and_reset()
  host.expect_call("pickup")
  assert(host.tick("target", false, false, false, false, true) == "hold")
  assert(host.tick("target", true, false, true, false, true) == "start")
  host.expect_call("pickup")
  assert(host.tick("finished", true, false, true, false, true) == "reset")
  return nil
end

local function source_loss()
  host.expect_call("pickup")
  assert(host.tick("decrypting", true, false, true, true, true) == "missing")
  assert(host.tick("decrypting", true, false, true, false, true) == "retire")
  assert(host.tick("decrypting", true, false, false, false, false) == "missing")
  return nil
end

local function work_completion()
  host.expect_call("pickup")
  host.stub_boolean("advance", true)
  assert(host.tick("decrypting", true, true, false, false, true) == "finish")
  host.stub_boolean("advance", false)
  assert(host.tick("decrypting", true, true, true, true, true) == "work")
  return nil
end

local function ineligible_completion()
  host.stub_boolean("advance", true)
  assert(host.tick("decrypting", true, true, true, true, false) == "finish")
  assert(host.tick("finished", true, true, true, true, false) == "reset")
  return nil
end

return {
  cases = cases, target_and_reset = target_and_reset, source_loss = source_loss,
  work_completion = work_completion, ineligible_completion = ineligible_completion,
}
