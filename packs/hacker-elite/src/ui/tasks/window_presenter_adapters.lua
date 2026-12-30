-- SPDX-License-Identifier: GPL-3.0-or-later
local shared = {
  ["file-copier"] = "file-tool",
  ["file-deleter"] = "file-tool",
  defrag = "file-tool",
  decrypter = "file-tool",
  ["log-deleter"] = "file-tool",
  ["log-undeleter"] = "file-tool",
  ["log-modifier"] = "file-tool",
  ["motion-sensor"] = "gateway-device",
  ["self-destruct"] = "gateway-device",
}

local function for_kind(kind)
  return shared[kind] or kind or ""
end

return {for_kind = for_kind}
