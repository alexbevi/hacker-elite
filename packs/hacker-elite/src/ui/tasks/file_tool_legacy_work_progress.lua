-- SPDX-License-Identifier: GPL-3.0-or-later
local progress = (...).file_tool_work_progress

local function handle(capability, version, previous, phase, outcome, slot, previous_cursor, cursor, extent,
                      previous_completed, required, completed, event_or_source_missing, worked)
  if capability == "file-copier" then return progress.copy(previous, phase, outcome, event_or_source_missing) end
  if capability == "file-deleter" then return progress.delete_file(previous, phase) end
  if capability == "decrypter" then return progress.decrypt(event_or_source_missing, worked) end
  if capability == "defrag" then return progress.defrag() end
  return progress.log(slot, previous_completed, completed)
end

return {handle = handle}
