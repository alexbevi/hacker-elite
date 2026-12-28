-- SPDX-License-Identifier: GPL-3.0-or-later
local captions = (...).file_tool_work_captions

local select_caption = {
  ["file-copier"] = captions.copy,
  ["file-deleter"] = captions.delete_file,
  decrypter = captions.decrypt,
  ["log-deleter"] = captions.delete_log,
  ["log-undeleter"] = captions.recover_log,
  defrag = captions.defrag,
}

local immediate = {
  ["status.downloading"] = true,
  ["status.deleting"] = true,
  ["status.decrypting"] = true,
  ["status.removing"] = true,
  ["status.recovering"] = true,
  ["status.working"] = true,
}

local function handle(capability, ...)
  local recipe, percent = select_caption[capability](...)
  if immediate[recipe] or (capability == "defrag" and recipe == "status.finished") then
    host.caption_immediately()
  end
  if percent then host.caption_percent(percent) end
  return recipe
end

return {handle = handle}
