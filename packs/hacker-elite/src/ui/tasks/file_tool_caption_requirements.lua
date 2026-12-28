-- SPDX-License-Identifier: GPL-3.0-or-later

local legacy_recipes = {
  decrypter = {"status.target", "status.decrypting", "status.finished", "status.failed"},
  ["log-deleter"] = {"status.target", "status.removing", "status.shifting-start", "status.shifting", "status.finished"},
  ["log-undeleter"] = {"status.target", "status.recovering", "status.finished"},
}

local function empty()
  return ""
end

local function compose(capability, work_captions)
  if work_captions then
    host.require_caption(capability == "file-copier" and "status.source" or "status.target")
  else
    for _, recipe in ipairs(legacy_recipes[capability] or {}) do
      host.require_caption(recipe)
    end
  end
  return "caption-requirements"
end

return {open = empty, handle = empty, compose = compose}
