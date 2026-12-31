-- SPDX-License-Identifier: GPL-3.0-or-later

local function reject(provider, renamed, expected)
  local diagnostic = host.prepare(provider, renamed)
  assert(host.contains(diagnostic, expected), provider .. ": " .. diagnostic)
  assert(host.world_unchanged() and host.save_unchanged(), provider .. " changed the world or save")
end

local function run()
  assert(host.remaining_mission("") == host.saved_mission(2), "The bundled rule must consume the first mission")
  assert(host.remaining_mission("attempt-queue-second") == host.saved_mission(1),
    "The second mission must be consumed without removing the first")
  assert(host.remaining_mission("attempt-authored-queue-second") == host.saved_mission(1),
    "A handler must be able to choose its own queue selector")
  assert(host.declined(), "Declining selection changed the pending assignments or world")
  reject("attempt-queue-invalid", false, "queue-selection")
  reject("attempt-queue-legacy-zero", false, "queue-selection")
  reject("attempt-authored-queue-foreign", false, "Scheduled pack event evaluation failed")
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
