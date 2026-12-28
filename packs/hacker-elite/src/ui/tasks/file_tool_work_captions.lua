-- SPDX-License-Identifier: GPL-3.0-or-later

local function copy(_, previous, phase, action)
  if action == "clear-source" then return "status.source" end
  if previous == phase or phase == "stored" then return "" end
  return "status." .. phase
end

local function delete_file(_, previous, phase)
  if previous == phase then return "" end
  return "status." .. phase
end

local function decrypt(_, previous, phase, outcome)
  if previous == phase then return "" end
  if phase == "decrypting" then return "status.decrypting" end
  if phase == "finished" then
    return outcome == "decrypted" and "status.finished" or "status.failed"
  end
  return ""
end

local function delete_log(version, previous, phase, outcome, slot, previous_cursor, cursor, extent)
  if outcome == "finished" or (outcome == "modified" and (version == 1 or version == 2)) then
    return "status.finished"
  end
  if phase == "removing" and previous ~= phase then return "status.removing" end
  if phase == "shifting" then
    if previous ~= phase then return "status.shifting-start" end
    if previous_cursor ~= cursor and slot >= 0 and extent > slot then
      local percent = math.modf((cursor - slot) * 100 / (extent - slot))
      return "status.shifting", percent
    end
  end
  return ""
end

local function recover_log(_, previous, phase, outcome)
  if outcome == "restored" or outcome == "finished" then return "status.finished" end
  if phase == "recovering" and previous ~= phase then return "status.recovering" end
  return ""
end

local function defrag(_, previous, phase)
  if phase == "finished" then return "status.finished" end
  if previous == "target" then return "status.working" end
  return ""
end

return {
  copy = copy,
  delete_file = delete_file,
  decrypt = decrypt,
  delete_log = delete_log,
  recover_log = recover_log,
  defrag = defrag,
}
