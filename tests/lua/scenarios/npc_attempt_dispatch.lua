-- SPDX-License-Identifier: GPL-3.0-or-later

local function reject(provider, renamed, expected)
  local diagnostic = host.prepare(provider, renamed)
  assert(host.contains(diagnostic, expected), provider .. ": " .. diagnostic)
  assert(host.world_unchanged() and host.save_unchanged(), provider .. " changed the world or save")
end

local function run()
  for _, provider in ipairs({
    "attempt-handler-mismatch", "attempt-handler-duplicate", "attempt-handler-inverted",
    "attempt-selected-reject", "attempt-compat-reject",
  }) do
    reject(provider, false, "Scheduled pack event evaluation failed")
  end
  reject("attempt-handler-incomplete", false, "Prepared NPC attempt was not completed")
  reject("attempt-handler-legacy", true, "Scheduled world event evaluation failed")
  return nil
end

return {run = run}
