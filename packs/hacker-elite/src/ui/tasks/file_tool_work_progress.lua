-- SPDX-License-Identifier: GPL-3.0-or-later

local function copy(previous, phase, action, event)
  if action == "clear-source" or (previous ~= phase and phase == "source") then return "reset" end
  if (event == "work" and previous == "downloading") or (previous ~= phase and phase == "destination") then
    return "update"
  end
  return "retain"
end

local function delete_file(previous, phase)
  if phase == "target" and previous ~= phase then return "reset" end
  if previous == "deleting" then return "update" end
  return "retain"
end

local function decrypt(source_missing, worked)
  if source_missing then return "reset" end
  if worked then return "update" end
  return "retain"
end

local function log(slot, previous_completed, completed)
  if slot >= 0 and completed ~= previous_completed then return "update" end
  return "retain"
end

local function defrag()
  return "update"
end

local function apply(action)
  if action == "update" then host.update_progress() end
  if action == "reset" then host.reset_progress() end
end

return {
  copy = copy,
  delete_file = delete_file,
  decrypt = decrypt,
  log = log,
  defrag = defrag,
  apply = apply,
}
