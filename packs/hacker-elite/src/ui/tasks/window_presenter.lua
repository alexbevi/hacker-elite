-- SPDX-License-Identifier: GPL-3.0-or-later

local shared_presenters = {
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

local function select_presenter(_, _, _, kind)
  return shared_presenters[kind] or kind or ""
end

return { select = select_presenter }
